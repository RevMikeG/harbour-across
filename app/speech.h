// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <QObject>
#include <QAudioInput>
#include <QAudioDeviceInfo>
#include <QAudioFormat>
#include <QBuffer>
#include <QByteArray>
#include <QLibrary>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <QVariantMap>
#include <QTimer>
#include <QFileInfo>
#include <QString>
#include <vector>
#include <cstdint>
#include "speechmodels.h"

class Speech : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool recording READ recording NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)

    typedef void (*ControlFn)();

    typedef int (*TranscribeFn)(
        const char *, const int16_t *, int,
        const char *, int, char *, int
    );

public:
    explicit Speech(SpeechModels *models, QObject *parent=nullptr)
        : QObject(parent),
          buffer(&pcm),
          speechModels(models),
          library("/usr/share/harbour-across/lib/libacross-whisper.so")
    {
        limit.setSingleShot(true);

        connect(&limit,&QTimer::timeout,
                this,&Speech::stopRecording);

        connect(&watcher,
                &QFutureWatcher<QVariantMap>::finished,
                this,&Speech::finished);
    }

    ~Speech() {
        limit.stop();
        stopAudio();

        if(active && cancelFn)
            cancelFn();

        watcher.waitForFinished();
        library.unload();
    }

    bool recording() const { return capturing; }

    bool busy() const { return capturing || active; }

    QString status() const { return message; }

    Q_INVOKABLE void startRecording(const QString &code) {
        if(busy()) return;

        if(speechModels->busy()) {
            setMessage("Wait for the model download to finish");
            return;
        }

        if(!speechModels->supports(code)) {
            setMessage("Speech recognition is unavailable for this language");
            return;
        }

        if(!loadEngine()) return;

        if(!QFileInfo::exists(modelPath())) {
            setMessage("Speech recognition model not installed");
            return;
        }

        language=code;
        pcm.clear();
        cancelled=false;

        QAudioFormat format;
        format.setSampleRate(16000);
        format.setChannelCount(1);
        format.setSampleSize(16);
        format.setCodec("audio/pcm");
        format.setByteOrder(QAudioFormat::LittleEndian);
        format.setSampleType(QAudioFormat::SignedInt);

        QAudioDeviceInfo device=
            QAudioDeviceInfo::defaultInputDevice();

        if(device.isNull() || !device.isFormatSupported(format)) {
            setMessage("Microphone format is not supported");
            return;
        }

        if(!buffer.open(QIODevice::WriteOnly)) {
            setMessage("Cannot initialise recording buffer");
            return;
        }

        audio=new QAudioInput(device,format,this);

        capturing=true;
        message="Recording... tap again to stop";
        emit changed();

        audio->start(&buffer);

        if(audio->error()!=QAudio::NoError) {
            stopAudio();
            pcm.clear();
            setMessage("Cannot access microphone");
            return;
        }

        limit.start(30000);
    }

    Q_INVOKABLE void stopRecording() {
        if(!capturing) return;

        limit.stop();
        stopAudio();

        if(pcm.size()<8000) {
            pcm.clear();
            setMessage("Recording is too short");
            return;
        }

        const QByteArray recording=pcm;
        pcm.clear();

        const QByteArray model=modelPath().toUtf8();
        const QByteArray lang=language.toUtf8();
        const TranscribeFn run=transcribeFn;

        prepareFn();

        cancelled=false;
        active=true;

        message="Recognising speech offline...";
        emit changed();

        watcher.setFuture(QtConcurrent::run(
            [recording,model,lang,run]() -> QVariantMap {

                const int count=recording.size()/2;

                std::vector<int16_t> samples(count);

                const unsigned char *data=
                    reinterpret_cast<const unsigned char *>(
                        recording.constData()
                    );

                for(int i=0;i<count;++i) {
                    const uint16_t value=
                        uint16_t(data[i*2]) |
                        (uint16_t(data[i*2+1]) << 8);

                    samples[i]=static_cast<int16_t>(value);
                }

                QByteArray output(65536,'\0');

                int rc=run(
                    model.constData(),
                    samples.data(),
                    count,
                    lang.constData(),
                    4,
                    output.data(),
                    output.size()
                );

                QVariantMap result;

                result["code"]=rc;

                if(rc==0)
                    result["text"]=
                        QString::fromUtf8(
                            output.constData()
                        ).trimmed();

                return result;
            }
        ));
    }

    Q_INVOKABLE void cancel() {
        limit.stop();

        if(capturing) {
            stopAudio();
            pcm.clear();
            setMessage("Cancelled");
            return;
        }

        if(active) {
            cancelled=true;

            if(cancelFn)
                cancelFn();

            setMessage("Cancelling recognition...");
        }
    }

signals:
    void changed();
    void recognised(QString text);

private:
    QString modelPath() const {
        return speechModels->activePath();
    }

    bool loadEngine() {
        if(transcribeFn && prepareFn && cancelFn)
            return true;

        if(!library.load()) {
            setMessage("Cannot load speech engine: "
                       + library.errorString());
            return false;
        }

        transcribeFn=reinterpret_cast<TranscribeFn>(
            library.resolve("lingua_whisper_transcribe")
        );

        prepareFn=reinterpret_cast<ControlFn>(
            library.resolve("lingua_whisper_prepare")
        );

        cancelFn=reinterpret_cast<ControlFn>(
            library.resolve("lingua_whisper_cancel")
        );

        if(!transcribeFn || !prepareFn || !cancelFn) {
            transcribeFn=nullptr;
            prepareFn=nullptr;
            cancelFn=nullptr;

            library.unload();

            setMessage("Speech engine interface is incomplete");
            return false;
        }

        return true;
    }

    void stopAudio() {
        capturing=false;

        if(audio) {
            audio->stop();
            delete audio;
            audio=nullptr;
        }

        buffer.close();
    }

    void setMessage(const QString &text) {
        message=text;
        emit changed();
    }

    void finished() {
        const QVariantMap result=watcher.result();

        active=false;

        const int code=result.value("code").toInt();

        if(cancelled || code==-2) {
            setMessage("Cancelled");
            return;
        }

        if(code!=0) {
            setMessage(
                QString("Speech recognition failed (%1)")
                    .arg(code)
            );
            return;
        }

        const QString text=result.value("text")
                                  .toString().trimmed();

        if(text.isEmpty()) {
            setMessage("No speech recognised");
            return;
        }

        setMessage("Speech recognised");
        emit recognised(text);
    }

    QByteArray pcm;
    QBuffer buffer;
    QAudioInput *audio=nullptr;

    SpeechModels *speechModels;

    QLibrary library;
    QFutureWatcher<QVariantMap> watcher;

    TranscribeFn transcribeFn=nullptr;
    ControlFn prepareFn=nullptr;
    ControlFn cancelFn=nullptr;

    QTimer limit;

    QString language,message;

    bool capturing=false;
    bool active=false;
    bool cancelled=false;
};
