// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <QString>
#include <QtGlobal>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QCryptographicHash>
#include <QSet>
#include <QDirIterator>

#include <QStringList>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QRegularExpression>

#include <archive.h>
#include <archive_entry.h>

#include <atomic>
#include <memory>

namespace VoiceInstall {

inline QString modelPath(const QString &root)
{
    QDir dir(root);

    QStringList files=dir.entryList(
        QStringList() << "*.onnx",
        QDir::Files | QDir::NoSymLinks
    );

    if(files.size()!=1)
        return QString();

    return dir.absoluteFilePath(files.first());
}

inline QString sharedDataPath()
{
#ifdef ACROSS_TEST_ESPEAK_DATA_PATH
    return QString::fromUtf8(
        ACROSS_TEST_ESPEAK_DATA_PATH
    );
#else
    return QStringLiteral(
        "/usr/share/harbour-across/espeak-ng-data"
    );
#endif
}

inline bool validEspeakData(const QString &path)
{
    if(!QFileInfo(path).isDir())
        return false;

    const QStringList required={
        "phondata",
        "phonindex",
        "phontab",
        "intonations"
    };

    for(const QString &name:required) {
        const QFileInfo file(path+"/"+name);

        if(!file.isFile() || file.size()<=0)
            return false;
    }

    return true;
}

inline QString sharedDataRevision()
{
    return QStringLiteral(
        "ed530aa113046142eb5115cf2fc9157854d0ffe1"
    );
}

inline QJsonObject voiceManifest(const QString &root)
{
    QFile file(root+"/across-voice.json");

    if(!file.open(QIODevice::ReadOnly)
       || file.size()>262144)
        return QJsonObject();

    QJsonParseError error;

    const QJsonDocument document=
        QJsonDocument::fromJson(file.readAll(),&error);

    if(error.error!=QJsonParseError::NoError
       || !document.isObject())
        return QJsonObject();

    return document.object();
}

inline bool validSharedManifest(const QString &root)
{
    const QJsonObject manifest=voiceManifest(root);

    const QJsonObject phonemization=
        manifest.value("phonemization").toObject();

    return manifest.value("schema").toInt()==1
        && manifest.value("id").toString()
            ==QFileInfo(root).fileName()
        && manifest.value("engine").toString()
            =="sherpa-onnx-vits"
        && phonemization.value("mode").toString()
            =="shared-espeak-ng"
        && phonemization.value("source_revision").toString()
            ==sharedDataRevision();
}


inline QString piperDataPath()
{
#ifdef ACROSS_TEST_PIPER_DATA_PATH
    return QString::fromUtf8(
        ACROSS_TEST_PIPER_DATA_PATH
    );
#else
    return QStringLiteral(
        "/usr/share/harbour-across/piper-espeak-ng-data"
    );
#endif
}

inline QString piperDataRevision()
{
    return QStringLiteral(
        "212928b394a96e8fd2096616bfd54e17845c48f6"
    );
}

inline QString configPath(const QString &root)
{
    const QString model=modelPath(root);

    if(model.isEmpty())
        return QString();

    const QFileInfo config(model+".json");

    if(!config.isFile() || config.isSymLink()
       || config.size()<=0
       || config.size()>2097152)
        return QString();

    return config.absoluteFilePath();
}

inline bool validPiperConfig(const QString &root)
{
    const QString path=configPath(root);

    if(path.isEmpty())
        return false;

    QFile file(path);

    if(!file.open(QIODevice::ReadOnly))
        return false;

    QJsonParseError error;

    const auto document=
        QJsonDocument::fromJson(file.readAll(),&error);

    if(error.error!=QJsonParseError::NoError
       || !document.isObject())
        return false;

    const auto config=document.object();

    // Piper defaults to eSpeak when phoneme_type
    // is absent. Explicit unsupported values are
    // still rejected.
    if(config.contains("phoneme_type")) {
        const auto type=config.value("phoneme_type");

        if(!type.isString()
           || type.toString()!="espeak")
            return false;
    }

    const auto phonemes=
        config.value("phoneme_id_map").toObject();

    if(phonemes.isEmpty() || phonemes.size()>4096)
        return false;

    const auto espeak=
        config.value("espeak").toObject();

    const QString voice=espeak.value("voice").toString();

    const QRegularExpression safeVoice(
        "^[A-Za-z0-9_+.-]{1,80}$"
    );

    if(!safeVoice.match(voice).hasMatch())
        return false;

    const auto audio=config.value("audio").toObject();

    const int rate=audio.value("sample_rate").toInt();

    if(rate<8000 || rate>192000)
        return false;

    return true;
}

inline bool validPiperManifest(const QString &root)
{
    const auto manifest=voiceManifest(root);

    const auto phonemization=
        manifest.value("phonemization").toObject();

    return manifest.value("schema").toInt()==1
        && manifest.value("id").toString()
            ==QFileInfo(root).fileName()
        && manifest.value("engine").toString()
            =="piper-vits"
        && phonemization.value("mode").toString()
            =="piper-shared-espeak-ng"
        && phonemization.value("source_revision").toString()
            ==piperDataRevision();
}

inline QString engine(const QString &root)
{
    if(!QFileInfo::exists(root+"/across-voice.json"))
        return QStringLiteral("sherpa-onnx-vits");

    if(validSharedManifest(root))
        return QStringLiteral("sherpa-onnx-vits");

    if(validPiperManifest(root))
        return QStringLiteral("piper-vits");

    return QString();
}

inline QString engineInputPath(const QString &root)
{
    const QString selected=engine(root);

    if(selected=="piper-vits")
        return configPath(root);

    if(selected=="sherpa-onnx-vits")
        return root+"/tokens.txt";

    return QString();
}

inline QString dataPath(const QString &root)
{
    const QString legacy=root+"/espeak-ng-data";
    const QString shared=sharedDataPath();

    // Explicit Across-format voice packs require shared data.
    if(QFileInfo::exists(root+"/across-voice.json")) {
        if(validSharedManifest(root)
           && validEspeakData(shared))
            return shared;

        if(validPiperManifest(root)
           && validEspeakData(piperDataPath()))
            return piperDataPath();

        return QString();
    }

    // Controlled Alpha 12 shared data experiment.
    if(qgetenv("ACROSS_TEST_SHARED_ESPEAK")=="1"
       && QFileInfo(root).fileName()
           =="vits-piper-en_GB-cori-high"
       && validEspeakData(shared)) {
        return shared;
    }

    if(validEspeakData(legacy))
        return legacy;

    return QString();
}

inline bool valid(const QString &root)
{
    if(!QFileInfo(root).isDir()
       || modelPath(root).isEmpty()
       || QFileInfo(modelPath(root)).size()<=0
       || dataPath(root).isEmpty())
        return false;

    const QString selected=engine(root);

    if(selected=="piper-vits")
        return validPiperConfig(root);

    if(selected=="sherpa-onnx-vits")
        return QFileInfo(root+"/tokens.txt").size()>0;

    return false;
}

inline bool verifyManifestFiles(
    const QString &root,
    const std::atomic<bool> *cancelled=nullptr
) {
    if(!QFileInfo::exists(root+"/across-voice.json"))
        return true; // Legacy voice pack.

    if(!validSharedManifest(root)
       && !validPiperManifest(root))
        return false;

    const QJsonObject manifest=voiceManifest(root);
    const QJsonArray files=manifest.value("files").toArray();

    if(files.isEmpty() || files.size()>100)
        return false;

    const QRegularExpression safeName(
        "^[A-Za-z0-9_.-]{1,200}$"
    );

    const QRegularExpression safeHash(
        "^[0-9a-f]{64}$"
    );

    QSet<QString> seen;

    for(const auto &entry:files) {
        if(cancelled && cancelled->load())
            return false;

        const QJsonObject item=entry.toObject();

        const QString name=item.value("name").toString();
        const QString expected=item.value("sha256").toString();

        if(!safeName.match(name).hasMatch()
           || name=="."
           || name==".."
           || name=="across-voice.json"
           || seen.contains(name)
           || !safeHash.match(expected).hasMatch())
            return false;

        const QFileInfo info(root+"/"+name);

        if(!info.isFile() || info.isSymLink())
            return false;

        const double size=item.value("size").toDouble(-1);

        if(size<=0 || size!=double(info.size()))
            return false;

        QFile file(info.absoluteFilePath());

        if(!file.open(QIODevice::ReadOnly))
            return false;

        QCryptographicHash hash(
            QCryptographicHash::Sha256
        );

        while(!file.atEnd()) {
            if(cancelled && cancelled->load())
                return false;

            const QByteArray chunk=file.read(65536);

            if(chunk.isEmpty())
                return false;

            hash.addData(chunk);
        }

        if(hash.result().toHex()!=expected.toLatin1())
            return false;

        seen.insert(name);
    }

    if(!seen.contains(QFileInfo(modelPath(root)).fileName())
       || !seen.contains("MODEL_CARD")
       || !seen.contains("LICENSING.md"))
        return false;

    if(engine(root)=="piper-vits") {
        if(!validPiperConfig(root)
           || !seen.contains(
               QFileInfo(configPath(root)).fileName()
           ))
            return false;
    } else {
        if(!seen.contains("tokens.txt"))
            return false;
    }

    QDirIterator iterator(
        root,
        QDir::AllEntries | QDir::NoDotAndDotDot |
        QDir::Hidden | QDir::System,
        QDirIterator::Subdirectories
    );

    while(iterator.hasNext()) {
        iterator.next();

        const QFileInfo file=iterator.fileInfo();

        if(!file.isFile() || file.isSymLink())
            return false;

        const QString name=QDir(root).relativeFilePath(
            file.absoluteFilePath()
        );

        if(name!="across-voice.json"
           && !seen.contains(name))
            return false;
    }

    return true;
}

inline QString extract(
    const QString &filename,
    const QString &destination,
    const QString &id,
    const std::atomic<bool> *cancelled=nullptr
) {
    const QRegularExpression safeId(
        "^[A-Za-z0-9_-]{1,160}$"
    );

    if(!safeId.match(id).hasMatch())
        return "Invalid voice identifier";

    if(!QDir().mkpath(destination))
        return "Cannot create voice storage";

    const QString finalPath=
        QDir(destination).absoluteFilePath(id);

    if(QFileInfo::exists(finalPath))
        return "Voice destination already exists";

    QTemporaryDir staging(
        QDir(destination).absoluteFilePath(".install-XXXXXX")
    );

    if(!staging.isValid())
        return "Cannot create temporary voice directory";

    std::unique_ptr<
        struct archive,
        decltype(&archive_read_free)
    > reader(
        archive_read_new(),
        &archive_read_free
    );

    if(!reader)
        return "Cannot initialise archive reader";

    if(archive_read_support_filter_bzip2(reader.get())
            != ARCHIVE_OK)
        return "Bzip2 compression is unavailable";

    archive_read_support_format_tar(reader.get());

    if(archive_read_open_filename(
        reader.get(),
        QFile::encodeName(filename).constData(),
        65536
    )!=ARCHIVE_OK)
        return "Cannot open voice archive";

    const qint64 maxBytes=512LL*1024*1024;

    qint64 totalBytes=0;
    int entries=0;
    int result=ARCHIVE_OK;

    struct archive_entry *entry=nullptr;

    while((result=archive_read_next_header(
        reader.get(),&entry
    ))==ARCHIVE_OK) {

        if(cancelled && cancelled->load())
            return "Installation cancelled";

        if(++entries>10000)
            return "Voice archive contains too many entries";

        const char *raw=archive_entry_pathname(entry);

        if(!raw)
            return "Invalid archive entry";

        QString relative=QString::fromUtf8(raw);

        if(relative.endsWith('/'))
            relative.chop(1);

        if(relative.isEmpty()
            || relative.startsWith('/')
            || relative.contains('\\')
            || relative.contains(QChar::ReplacementCharacter))
            return "Unsafe archive path";

        const QStringList parts=relative.split('/');

        for(const QString &part:parts) {
            if(part.isEmpty()
                || part=="."
                || part=="..")
                return "Unsafe archive path";
        }

        if(parts.first()!=id)
            return "Unexpected voice archive directory";

        if(archive_entry_symlink(entry)
            || archive_entry_hardlink(entry))
            return "Archive links are not permitted";

        const QString path=
            QDir(staging.path()).absoluteFilePath(relative);

        const auto type=archive_entry_filetype(entry);

        if(type==AE_IFDIR) {
            if(!QDir().mkpath(path))
                return "Cannot create voice directory";

            continue;
        }

        if(type!=AE_IFREG)
            return "Unsupported archive entry type";

        const qint64 declared=archive_entry_size(entry);

        if(declared<0 || declared>maxBytes-totalBytes)
            return "Voice archive exceeds storage limit";

        if(!QDir().mkpath(QFileInfo(path).absolutePath()))
            return "Cannot create voice file directory";

        if(QFileInfo::exists(path))
            return "Duplicate voice archive entry";

        QFile file(path);

        if(!file.open(QIODevice::WriteOnly))
            return "Cannot create voice file";

        char chunk[65536];
        qint64 written=0;

        for(;;) {
            if(cancelled && cancelled->load())
                return "Installation cancelled";

            const auto count=archive_read_data(
                reader.get(),chunk,sizeof(chunk)
            );

            if(count<0)
                return "Voice archive decompression failed";

            if(count==0)
                break;

            if(count>declared-written
                || count>maxBytes-totalBytes)
                return "Voice archive exceeds expected size";

            if(file.write(chunk,count)!=count)
                return "Cannot write voice data";

            written+=count;
            totalBytes+=count;
        }

        if(written!=declared || !file.flush())
            return "Incomplete voice file";

        file.close();

        if(file.error()!=QFileDevice::NoError)
            return "Cannot finish writing voice file";
    }

    if(result!=ARCHIVE_EOF)
        return "Invalid or incomplete voice archive";

    const QString installed=
        QDir(staging.path()).absoluteFilePath(id);

    if(!valid(installed))
        return "Voice model files are incomplete";

    if(!verifyManifestFiles(installed,cancelled)) {
        if(cancelled && cancelled->load())
            return "Installation cancelled";

        return "Voice manifest verification failed";
    }

    if(cancelled && cancelled->load())
        return "Installation cancelled";

    if(!QDir().rename(installed,finalPath))
        return "Cannot activate installed voice";

    return QString();
}

}
