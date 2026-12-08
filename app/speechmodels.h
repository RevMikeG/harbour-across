// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QCryptographicHash>
#include <QStandardPaths>
#include <QSaveFile>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QSettings>
#include <QTimer>
#include <QUrl>

#include "speech-model-info.h"

class SpeechModels : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(double progress READ progress NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString selected READ selected NOTIFY changed)
    Q_PROPERTY(QString downloading READ downloading NOTIFY changed)
    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    explicit SpeechModels(QObject *parent=nullptr)
        : QObject(parent),
          hash(QCryptographicHash::Sha256)
    {
        preference=QSettings().value(
            "speech/model","tiny"
        ).toString();

        if(!info(preference))
            preference="tiny";

        timeout.setSingleShot(true);

        connect(&timeout,&QTimer::timeout,
                this,[this](){
            fail("Speech model download timed out");
        });
    }

    ~SpeechModels() {
        cleanup();
    }

    bool busy() const {
        return reply!=nullptr;
    }

    double progress() const {
        return fraction;
    }

    QString status() const {
        return message;
    }

    QString downloading() const {
        return current;
    }

    int revision() const {
        return generation;
    }

    QString selected() const {
        if(installed(preference))
            return preference;

        if(installed("tiny"))
            return "tiny";

        if(installed("base"))
            return "base";

        return preference;
    }

    Q_INVOKABLE bool installed(const QString &id) const {
        const SpeechModelInfo *m=info(id);

        if(!m)
            return false;

        QFileInfo f(path(id));

        return f.isFile() && f.size()==m->size;
    }

    Q_INVOKABLE bool ready() const {
        return installed(selected());
    }

    Q_INVOKABLE QString storage(const QString &id) const {
        const SpeechModelInfo *m=info(id);

        if(!m)
            return QString();

        return QString::number(
            m->size/1000000.0,'f',1
        )+" MB";
    }

    Q_INVOKABLE bool supports(const QString &code) const {
        static const QStringList supported=
            QString("en zh de es ru ko fr ja pt tr pl ca nl ar "
                    "sv it id hi fi vi he uk el ms cs ro da hu "
                    "ta no th ur hr bg lt la mi ml cy sk te fa "
                    "lv bn sr az sl kn et mk br eu is hy ne mn "
                    "bs kk sq sw gl mr pa si km sn yo so af oc "
                    "ka be tg sd gu am yi lo uz fo ht ps tk nn "
                    "mt sa lb my bo tl mg as tt haw ln ha ba jw "
                    "su").split(' ');

        return supported.contains(code);
    }

    QString path(const QString &id) const {
        const SpeechModelInfo *m=info(id);

        if(!m)
            return QString();

        return root()+"/"+m->filename;
    }

    QString activePath() const {
        return ready() ? path(selected()) : QString();
    }

    Q_INVOKABLE void select(const QString &id) {
        if(busy() || !installed(id))
            return;

        preference=id;

        QSettings().setValue("speech/model",id);

        notify();
    }

    Q_INVOKABLE void remove(const QString &id) {
        if(busy() || !info(id))
            return;

        if(QFile::remove(path(id))) {
            message="Speech model removed";
        } else {
            message="Cannot remove speech model";
        }

        notify();
    }

    Q_INVOKABLE void download(const QString &id) {
        if(busy() || installed(id))
            return;

        const SpeechModelInfo *m=info(id);

        if(!m)
            return;

        if(!QDir().mkpath(root())) {
            fail("Cannot create speech model directory");
            return;
        }

        current=id;
        fraction=0;
        redirects=0;

        message="Downloading speech model...";

        QUrl url(
            QString("https://huggingface.co/ggerganov/"
                    "whisper.cpp/resolve/5359861c739e955e79d9a303bcbc70fb988958b1/")+
            m->filename
        );

        request(url);
    }

    Q_INVOKABLE void cancel() {
        if(!busy())
            return;

        cleanup();

        message="Download cancelled";

        notify();
    }

signals:
    void changed();

private:
    static const SpeechModelInfo *info(const QString &id) {
        for(const auto &m:speechModelInfo) {
            if(id==QString::fromLatin1(m.id))
                return &m;
        }

        return nullptr;
    }

    QString root() const {
        return QStandardPaths::writableLocation(
            QStandardPaths::AppDataLocation
        )+"/speech-models";
    }

    void notify() {
        ++generation;
        emit changed();
    }

    void request(const QUrl &url) {
        if(url.scheme()!="https" ||
           !url.isValid() ||
           redirects>8) {
            fail("Invalid speech model download redirect");
            return;
        }

        delete file;
        file=new QSaveFile(path(current));

        file->setDirectWriteFallback(false);

        if(!file->open(QIODevice::WriteOnly)) {
            fail("Cannot open speech model destination");
            return;
        }

        hash.reset();
        received=0;

        QNetworkRequest req(url);

        req.setRawHeader(
            "User-Agent","Across-Sailfish/0.3.0"
        );

        reply=network.get(req);

        connect(reply,&QNetworkReply::readyRead,
                this,&SpeechModels::consume);

        connect(reply,&QNetworkReply::finished,
                this,&SpeechModels::finished);

        timeout.start(60000);

        notify();
    }

    void consume() {
        if(!reply)
            return;

        timeout.start(60000);

        const QByteArray data=reply->readAll();

        int statusCode=reply->attribute(
            QNetworkRequest::HttpStatusCodeAttribute
        ).toInt();

        // Never write an HTTP redirect or error page
        // into a model file.
        if(statusCode!=200)
            return;

        const SpeechModelInfo *m=info(current);

        if(!m ||
           received+data.size()>m->size) {
            fail("Speech model exceeds expected size");
            return;
        }

        if(file->write(data)!=data.size()) {
            fail("Cannot write speech model");
            return;
        }

        hash.addData(data);

        received+=data.size();

        fraction=double(received)/double(m->size);

        emit changed();
    }

    void finished() {
        if(!reply)
            return;

        QVariant redirect=reply->attribute(
            QNetworkRequest::RedirectionTargetAttribute
        );

        if(redirect.isValid()) {
            QUrl next=reply->url().resolved(
                redirect.toUrl()
            );

            reply->deleteLater();
            reply=nullptr;

            ++redirects;

            request(next);

            return;
        }

        if(reply->error()!=QNetworkReply::NoError) {
            fail("Speech model download failed: "+
                 reply->errorString());
            return;
        }

        const int statusCode=reply->attribute(
            QNetworkRequest::HttpStatusCodeAttribute
        ).toInt();

        if(statusCode!=200) {
            fail("Unexpected HTTP response");
            return;
        }

        consume();

        if(!reply)
            return;

        const SpeechModelInfo *m=info(current);

        if(!m ||
           received!=m->size ||
           hash.result().toHex()!=QByteArray(m->sha256)) {
            fail("Speech model verification failed");
            return;
        }

        if(!file->commit()) {
            fail("Cannot install verified speech model");
            return;
        }

        const QString completed=current;

        cleanup();

        preference=completed;

        QSettings().setValue(
            "speech/model",completed
        );

        message="Speech model installed";

        fraction=1;

        notify();
    }

    void cleanup() {
        timeout.stop();

        if(reply) {
            QNetworkReply *old=reply;
            reply=nullptr;

            old->disconnect(this);
            old->abort();
            old->deleteLater();
        }

        delete file;
        file=nullptr;

        current.clear();
        fraction=0;
        received=0;
    }

    void fail(const QString &error) {
        cleanup();

        message=error;

        notify();
    }

    QNetworkAccessManager network;
    QNetworkReply *reply=nullptr;
    QSaveFile *file=nullptr;

    QCryptographicHash hash;
    QTimer timeout;

    QString preference,current,message;

    qint64 received=0;

    double fraction=0;

    int redirects=0;
    int generation=0;
};
