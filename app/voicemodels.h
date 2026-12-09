// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QCryptographicHash>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <QSettings>
#include <QTimer>
#include <QLocale>
#include <QDir>
#include <QFile>
#include <QUrl>
#include <atomic>

#include "voiceinstall.h"
#include "voiceapproval.h"
#include "voiceattribution.h"
#include "languagenames.h"

class VoiceModels : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool installing READ installing NOTIFY changed)
    Q_PROPERTY(bool verifying READ verifying NOTIFY changed)
    Q_PROPERTY(double progress READ progress NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString downloading READ downloading NOTIFY changed)
    Q_PROPERTY(int revision READ revision NOTIFY inventoryChanged)

public:
    explicit VoiceModels(QObject *parent=nullptr)
        : QObject(parent),
          hash(QCryptographicHash::Sha256)
    {
        QFile file(
            "/usr/share/harbour-across/tts-voices.json"
        );

        if(file.open(QIODevice::ReadOnly)) {
            const QJsonArray array=
                QJsonDocument::fromJson(file.readAll())
                .object().value("voices").toArray();

            for(const auto &entry:array) {
                QVariantMap voice=
                    entry.toObject().toVariantMap();

                const QString id=voice.value("id").toString();

                if(!QRegularExpression(
                    "^[A-Za-z0-9_-]{1,160}$"
                ).match(id).hasMatch())
                    continue;

                if(!VoiceApproval::permitted(voice)) {
                    // Preserve known installed voices, never their download URL.
                    voice.remove("url");
                    voice.remove("sha256");
                    voice["legacyOnly"]=true;
                    legacyVoices.append(voice);
                    continue;
                }

                voices.append(voice);
            }
        }

        QFile legacyFile(
            "/usr/share/harbour-across/tts-legacy-voices.json"
        );

        if(legacyFile.open(QIODevice::ReadOnly)) {
            const QJsonArray array=
                QJsonDocument::fromJson(legacyFile.readAll())
                .object().value("voices").toArray();

            for(const auto &entry:array) {
                QVariantMap voice=
                    entry.toObject().toVariantMap();

                const QString id=voice.value("id").toString();

                if(!QRegularExpression(
                    "^[A-Za-z0-9_-]{1,160}$"
                ).match(id).hasMatch())
                    continue;

                voice.remove("url");
                voice.remove("sha256");
                voice["legacyOnly"]=true;

                bool known=false;
                for(const QVariant &entry:legacyVoices) {
                    if(entry.toMap().value("id").toString()==id) {
                        known=true;
                        break;
                    }
                }
                if(!known)
                    legacyVoices.append(voice);
            }
        }

        timeout.setSingleShot(true);

        connect(&timeout,&QTimer::timeout,this,[this](){
            fail("Voice download timed out");
        });

        connect(&watcher,
                &QFutureWatcher<QString>::finished,
                this,&VoiceModels::installationFinished);
        connect(&verificationWatcher,&QFutureWatcher<QString>::finished,this,[this](){
            const QString error=verificationWatcher.result();
            verificationActive=false;
            message=error.isEmpty() ? QStringLiteral("Installed voice files verified") : error;
            notify();
        });
    }

    ~VoiceModels() {
        cancelled.store(true);
        watcher.waitForFinished();
        verificationWatcher.waitForFinished();
        cleanup();
    }

    bool busy() const {
        return reply!=nullptr || extracting || verificationActive;
    }

    bool verifying() const { return verificationActive; }

    bool installing() const {
        return extracting;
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

    Q_INVOKABLE QVariantList available(
        const QString &language=QString()
    ) const {
        QVariantList result;

        for(const QVariant &entry:voices) {
            const QVariantMap voice=entry.toMap();

            if(language.isEmpty()
                || voice.value("language").toString()
                    ==language)
                result.append(voice);
        }

        for(const QVariant &entry:legacyVoices) {
            const QVariantMap voice=entry.toMap();
            const QString id=voice.value("id").toString();

            if(!downloadInfo(id).isEmpty())
                continue;

            if(!installed(id))
                continue;

            if(language.isEmpty()
                || voice.value("language").toString()
                    ==language)
                result.append(voice);
        }

        return result;
    }

    Q_INVOKABLE bool supports(
        const QString &language
    ) const {
        return !language.isEmpty() && !available(language).isEmpty();
    }

    Q_INVOKABLE bool installed(
        const QString &id
    ) const {
        return !info(id).isEmpty()
            && VoiceInstall::valid(path(id));
    }

    Q_INVOKABLE QString selected(
        const QString &language
    ) const {
        const QString preferred=QSettings().value(
            "tts/voice/"+language
        ).toString();

        if(installed(preferred)
            && info(preferred).value("language").toString()
                ==language)
            return preferred;

        for(const QVariant &entry:available(language)) {
            const QString id=
                entry.toMap().value("id").toString();

            if(installed(id))
                return id;
        }

        return QString();
    }

    Q_INVOKABLE bool ready(
        const QString &language
    ) const {
        return !selected(language).isEmpty();
    }

    Q_INVOKABLE QString storage(
        const QString &id
    ) const {
        return QString::number(
            info(id).value("size").toLongLong()/1048576.0,
            'f',1
        )+" MiB";
    }

    Q_INVOKABLE QString localeName(
        const QString &locale
    ) const {
        return LanguageNames::regional(locale);
    }

    QString path(const QString &id) const {
        if(info(id).isEmpty())
            return QString();

        return QDir(root()).absoluteFilePath(id);
    }

    QString activePath(const QString &language) const {
        return path(selected(language));
    }

    void setPlaybackBusy(bool value) { playbackBusy=value; }

    Q_INVOKABLE QVariantMap voiceInformation(const QString &id) const {
        QVariantMap result;
        if(info(id).isEmpty()) return result;
        const auto m=VoiceAttribution::identity(id);
        const bool present=installed(id);
        result=m.toVariantMap();
        result["installed"]=present;
        result["canVerify"]=present && !m.isEmpty();
        const auto record=present ? VoiceAttribution::readRecord(path(id),m) : QJsonObject();
        result["verification"]=record.value("verification").toString();
        result["verified_at"]=record.value("verified_at").toString();
        return result;
    }

    Q_INVOKABLE void verifyVoice(const QString &id) {
        if(busy() || playbackBusy || !installed(id)) return;
        const auto m=VoiceAttribution::identity(id);
        if(m.isEmpty()) { message="No trusted voice identity available"; notify(); return; }
        const QString directory=path(id);
        verificationActive=true;
        message="Verifying installed voice files...";
        emit changed();
        verificationWatcher.setFuture(QtConcurrent::run([directory,m](){
            return VoiceAttribution::verify(directory,m);
        }));
    }

    Q_INVOKABLE void select(const QString &id) {
        if(busy() || playbackBusy || !installed(id))
            return;

        const QString language=
            info(id).value("language").toString();

        QSettings().setValue(
            "tts/voice/"+language,id
        );

        message="Voice selected";
        notify();
    }

    Q_INVOKABLE void remove(const QString &id) {
        if(busy() || playbackBusy || !installed(id))
            return;

        if(!VoiceAttribution::invalidate(path(id))) {
            message="Cannot remove previous voice attribution";
            notify();
            return;
        }
        if(QDir(path(id)).removeRecursively())
            message="Voice removed";
        else
            message="Cannot remove voice";

        notify();
    }

    Q_INVOKABLE void download(const QString &id) {
        if(busy() || playbackBusy || installed(id))
            return;

        const QVariantMap voice=downloadInfo(id);

        if(voice.isEmpty())
            return;

        if(!QDir().mkpath(root())) {
            fail("Cannot create voice storage");
            return;
        }

        if(!VoiceAttribution::invalidate(path(id))) {
            fail("Cannot invalidate previous voice attribution");
            return;
        }
        current=id;
        cancelled.store(false);
        redirects=0;
        received=0;
        fraction=0;

        message="Downloading neural voice...";

        request(QUrl(voice.value("url").toString()));
    }

    Q_INVOKABLE void cancel() {
        if(extracting) {
            cancelled.store(true);
            message="Cancelling voice installation...";
            emit changed();
            return;
        }

        if(reply) {
            cleanup();
            message="Voice download cancelled";
            notify();
        }
    }

signals:
    void changed();
    void inventoryChanged();

private:
    QVariantMap downloadInfo(const QString &id) const {
        for(const QVariant &entry:voices) {
            const QVariantMap voice=entry.toMap();

            if(voice.value("id").toString()==id
               && VoiceApproval::permitted(voice))
                return voice;
        }

        return QVariantMap();
    }

    QVariantMap info(const QString &id) const {
        const QVariantMap currentInfo=downloadInfo(id);

        if(!currentInfo.isEmpty())
            return currentInfo;

        for(const QVariant &entry:legacyVoices) {
            const QVariantMap voice=entry.toMap();

            if(voice.value("id").toString()==id)
                return voice;
        }

        return QVariantMap();
    }

    QString root() const {
        return QStandardPaths::writableLocation(
            QStandardPaths::AppDataLocation
        )+"/tts-voices";
    }

    void notify() {
        ++generation;
        emit inventoryChanged();
        emit changed();
    }

    void request(const QUrl &url) {
        if(!url.isValid()
            || url.scheme()!="https"
            || redirects>8) {
            fail("Invalid voice download redirect");
            return;
        }

        delete temporary;

        temporary=new QTemporaryFile(
            root()+"/.download-XXXXXX"
        );

        if(!temporary->open()) {
            fail("Cannot create temporary download");
            return;
        }

        received=0;
        hash.reset();

        QNetworkRequest req(url);

        req.setRawHeader(
            "User-Agent","Across-Sailfish/0.3.0"
        );

        reply=network.get(req);

        connect(reply,&QNetworkReply::readyRead,
                this,&VoiceModels::consume);

        connect(reply,&QNetworkReply::finished,
                this,&VoiceModels::downloadFinished);

        timeout.start(60000);

        emit changed();
    }

    void consume() {
        if(!reply)
            return;

        timeout.start(60000);

        const QByteArray data=reply->readAll();

        const int statusCode=reply->attribute(
            QNetworkRequest::HttpStatusCodeAttribute
        ).toInt();

        if(statusCode!=200)
            return;

        const qint64 expected=
            info(current).value("size").toLongLong();

        if(received+data.size()>expected) {
            fail("Voice archive exceeds expected size");
            return;
        }

        if(temporary->write(data)!=data.size()) {
            fail("Cannot write voice download");
            return;
        }

        hash.addData(data);
        received+=data.size();

        const double next=double(received)/double(expected);
        if(next-fraction>=0.005 || received==expected) {
            fraction=next;
            emit changed();
        }
    }

    void downloadFinished() {
        if(!reply)
            return;

        const QVariant redirect=reply->attribute(
            QNetworkRequest::RedirectionTargetAttribute
        );

        if(redirect.isValid()) {
            const QUrl next=
                reply->url().resolved(redirect.toUrl());

            reply->deleteLater();
            reply=nullptr;

            ++redirects;

            request(next);
            return;
        }

        if(reply->error()!=QNetworkReply::NoError) {
            fail("Voice download failed: "+
                 reply->errorString());
            return;
        }

        if(reply->attribute(
            QNetworkRequest::HttpStatusCodeAttribute
        ).toInt()!=200) {
            fail("Unexpected HTTP response");
            return;
        }

        consume();

        if(!reply)
            return;

        const QVariantMap voice=info(current);

        if(received!=voice.value("size").toLongLong()
            || hash.result().toHex()!=
                voice.value("sha256").toString().toLatin1()) {
            fail("Voice checksum verification failed");
            return;
        }

        if(!temporary->flush()) {
            fail("Cannot finish voice download");
            return;
        }

        temporary->close();

        timeout.stop();

        reply->deleteLater();
        reply=nullptr;

        const QString filename=temporary->fileName();
        const QString destination=root();
        const QString id=current;

        extracting=true;
        fraction=1;

        message="Installing verified voice...";

        emit changed();

        // Capture the approval before starting the worker. Development
        // downloads without an exact public approval remain unverified.
        const auto approved=VoiceApproval::matches(voice,VoiceApproval::approvals())
            ? VoiceAttribution::identity(id) : QJsonObject();

        watcher.setFuture(QtConcurrent::run(
            [this,filename,destination,id,approved]() {
                const QString error=VoiceInstall::extract(
                    filename,
                    destination,
                    id,
                    &cancelled
                );
                if(!error.isEmpty() || approved.isEmpty())
                    return error;

                const QString directory=QDir(destination).absoluteFilePath(id);
                const QString verificationError=VoiceAttribution::verify(directory,approved);
                if(verificationError.isEmpty() && !cancelled.load())
                    return QString();

                // Never select a failed approved installation.
                const bool invalidated=VoiceAttribution::invalidate(directory);
                const bool removed=QDir(directory).removeRecursively();
                if(!invalidated || !removed)
                    return QStringLiteral("Voice verification failed; cleanup incomplete");
                return cancelled.load()
                    ? QStringLiteral("Installation cancelled")
                    : verificationError;
            }
        ));
    }

    void installationFinished() {
        const QString error=watcher.result();
        const QString id=current;

        extracting=false;

        cleanup();

        if(!error.isEmpty()) {
            message=error;
        } else {
            const QString language=
                info(id).value("language").toString();

            QSettings().setValue(
                "tts/voice/"+language,id
            );

            fraction=1;
            message="Voice installed and selected";
        }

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

        delete temporary;
        temporary=nullptr;

        current.clear();
        fraction=0;
        received=0;
    }

    void fail(const QString &error) {
        cleanup();

        message=error;

        notify();
    }

    QVariantList voices;
    QVariantList legacyVoices;

    QNetworkAccessManager network;
    QNetworkReply *reply=nullptr;
    QTemporaryFile *temporary=nullptr;

    QCryptographicHash hash;
    QFutureWatcher<QString> watcher;
    QFutureWatcher<QString> verificationWatcher;
    bool verificationActive=false;
    QTimer timeout;

    std::atomic<bool> cancelled{false};

    QString current,message;

    qint64 received=0;

    double fraction=0;

    int redirects=0;
    int generation=0;

    bool extracting=false;
    bool playbackBusy=false;
};
