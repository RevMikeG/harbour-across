// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <QObject>
#include <QAudioOutput>
#include <QAudioDeviceInfo>
#include <QAudioFormat>
#include <QBuffer>
#include <QByteArray>
#include <QLibrary>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <QVariantMap>
#include <QFileInfo>
#include <QSettings>
#include <QtGlobal>
#include <QDebug>
#include <cstdint>
#include "voicemodels.h"

class Tts : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool playing READ playing NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(double speed READ speed WRITE setSpeed NOTIFY changed)

    typedef void (*ControlFn)();
    typedef void (*FreeFn)(void *);

    typedef int (*GenerateFn)(
        const char *, const char *, const char *,
        const char *, int, float,
        int16_t **, int *, int *
    );

public:
    explicit Tts(VoiceModels *models, QObject *parent=nullptr)
        : QObject(parent),
          buffer(&pcm),
          voiceModels(models),
          library("/usr/share/harbour-across/lib/libacross-tts.so")
    {
        rate=qBound(
            0.5,
            QSettings().value("tts/speed",1.0).toDouble(),
            2.0
        );

        connect(&watcher,
                &QFutureWatcher<QVariantMap>::finished,
                this,&Tts::finished);
    }

    ~Tts() {
        stopPlayback();

        if(generating && cancelFn)
            cancelFn();

        watcher.waitForFinished();
        library.unload();
    }

    bool busy() const {
        return generating || output!=nullptr;
    }

    bool playing() const {
        return output!=nullptr;
    }

    QString status() const {
        return message;
    }

    double speed() const {
        return rate;
    }

    void setSpeed(double value) {
        rate=qBound(0.5,value,2.0);
        QSettings().setValue("tts/speed",rate);
        emit changed();
    }

    Q_INVOKABLE bool supports(const QString &code) const {
        return voiceModels->supports(code);
    }

    Q_INVOKABLE void speak(
        const QString &text,
        const QString &language
    ) {
        if(busy() || voiceModels->busy())
            return;

        if(!supports(language)) {
            setMessage("No voice installed for this language");
            return;
        }

        if(text.trimmed().isEmpty())
            return;

        if(text.size()>1000) {
            setMessage("Please use fewer than 1,000 characters");
            return;
        }

        if(!loadEngine())
            return;

        const QString root=voiceModels->activePath(language);
        if(root.isEmpty() || !VoiceInstall::valid(root)) {
            setMessage("No voice installed for this language");
            return;
        }

        const QByteArray model=VoiceInstall::modelPath(root).toUtf8();

        const QByteArray tokens=
            (root+"/tokens.txt").toUtf8();

        const QByteArray data=
            VoiceInstall::dataPath(root).toUtf8();

        qInfo() << "Across TTS data directory:"
                << QString::fromUtf8(data);

        if(!QFileInfo::exists(QString::fromUtf8(model)) ||
           !QFileInfo::exists(QString::fromUtf8(tokens)) ||
           !QFileInfo(QString::fromUtf8(data)).isDir()) {
            setMessage("Voice model is missing");
            return;
        }

        const QByteArray input=text.trimmed().toUtf8();

        const GenerateFn run=generateFn;
        const FreeFn release=freeFn;
        const float speakingRate=static_cast<float>(rate);

        prepareFn();

        cancelled=false;
        generating=true;

        setMessage("Generating speech offline...");

        watcher.setFuture(QtConcurrent::run(
            [model,tokens,data,input,run,release,speakingRate]()
                -> QVariantMap {

                int16_t *samples=nullptr;
                int count=0;
                int sampleRate=0;

                int rc=run(
                    model.constData(),
                    tokens.constData(),
                    data.constData(),
                    input.constData(),
                    4,
                    speakingRate,
                    &samples,
                    &count,
                    &sampleRate
                );

                QVariantMap result;

                result["code"]=rc;
                result["rate"]=sampleRate;

                if(rc==0 && samples &&
                   count>0 &&
                   count<20000000 &&
                   sampleRate>0 &&
                   sampleRate<=192000) {

                    result["pcm"]=QByteArray(
                        reinterpret_cast<const char *>(samples),
                        count*sizeof(int16_t)
                    );
                }

                if(samples)
                    release(samples);

                return result;
            }
        ));
    }

    Q_INVOKABLE void cancel() {
        if(generating) {
            cancelled=true;

            if(cancelFn)
                cancelFn();

            setMessage("Cancelling speech synthesis...");
            return;
        }

        stopPlayback();
        setMessage("Playback stopped");
    }

signals:
    void changed();

private:
    bool loadEngine() {
        if(generateFn && freeFn &&
           prepareFn && cancelFn)
            return true;

        if(!library.load()) {
            setMessage("Cannot load speech engine: "
                       +library.errorString());
            return false;
        }

        generateFn=reinterpret_cast<GenerateFn>(
            library.resolve("lingua_tts_generate")
        );

        freeFn=reinterpret_cast<FreeFn>(
            library.resolve("lingua_tts_free")
        );

        prepareFn=reinterpret_cast<ControlFn>(
            library.resolve("lingua_tts_prepare")
        );

        cancelFn=reinterpret_cast<ControlFn>(
            library.resolve("lingua_tts_cancel")
        );

        if(!generateFn || !freeFn ||
           !prepareFn || !cancelFn) {

            generateFn=nullptr;
            freeFn=nullptr;
            prepareFn=nullptr;
            cancelFn=nullptr;

            library.unload();

            setMessage("Speech engine interface is incomplete");
            return false;
        }

        return true;
    }

    void finished() {
        const QVariantMap result=watcher.result();

        generating=false;

        const int code=result.value("code").toInt();

        if(cancelled || code==-2) {
            setMessage("Cancelled");
            return;
        }

        if(code!=0) {
            setMessage(
                QString("Speech synthesis failed (%1)").arg(code)
            );
            return;
        }

        pcm=result.value("pcm").toByteArray();

        const int sampleRate=result.value("rate").toInt();

        if(pcm.isEmpty() || sampleRate<=0) {
            setMessage("No audio generated");
            return;
        }

        QAudioFormat format;

        format.setSampleRate(sampleRate);
        format.setChannelCount(1);
        format.setSampleSize(16);
        format.setCodec("audio/pcm");
        format.setByteOrder(QAudioFormat::LittleEndian);
        format.setSampleType(QAudioFormat::SignedInt);

        QAudioDeviceInfo device=
            QAudioDeviceInfo::defaultOutputDevice();

        if(device.isNull() ||
           !device.isFormatSupported(format)) {

            pcm.clear();

            setMessage("Audio output format is not supported");
            return;
        }

        if(!buffer.open(QIODevice::ReadOnly)) {
            pcm.clear();
            setMessage("Cannot initialise audio playback");
            return;
        }

        output=new QAudioOutput(device,format,this);

        connect(
            output,
            &QAudioOutput::stateChanged,
            this,
            &Tts::audioStateChanged,
            Qt::QueuedConnection
        );

        setMessage("Playing speech...");

        output->start(&buffer);

        if(output->error()!=QAudio::NoError) {
            stopPlayback();
            setMessage("Cannot start audio playback");
        }
    }

    void audioStateChanged(QAudio::State state) {
        if(!output || sender()!=output)
            return;

        if(state==QAudio::IdleState && buffer.atEnd()) {
            stopPlayback();
            setMessage("Playback complete");
        } else if(state==QAudio::StoppedState &&
                  output->error()!=QAudio::NoError) {
            stopPlayback();
            setMessage("Audio playback failed");
        }
    }

    void stopPlayback() {
        if(output) {
            QAudioOutput *old=output;
            output=nullptr;

            old->disconnect(this);
            old->stop();
            delete old;
        }

        buffer.close();
        pcm.clear();
    }

    void setMessage(const QString &text) {
        message=text;
        emit changed();
    }

    QByteArray pcm;
    QBuffer buffer;
    VoiceModels *voiceModels;

    QAudioOutput *output=nullptr;

    QLibrary library;
    QFutureWatcher<QVariantMap> watcher;

    GenerateFn generateFn=nullptr;
    FreeFn freeFn=nullptr;
    ControlFn prepareFn=nullptr;
    ControlFn cancelFn=nullptr;

    QString message;

    double rate=1.0;

    bool generating=false;
    bool cancelled=false;
};
