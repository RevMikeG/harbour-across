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
    return QStringLiteral(
        "/usr/share/harbour-across/espeak-ng-data"
    );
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

inline QString dataPath(const QString &root)
{
    const QString legacy=root+"/espeak-ng-data";
    const QString shared=sharedDataPath();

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
    return QFileInfo(root).isDir()
        && !modelPath(root).isEmpty()
        && QFileInfo(modelPath(root)).size()>0
        && QFileInfo(root+"/tokens.txt").size()>0
        && !dataPath(root).isEmpty();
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

    if(cancelled && cancelled->load())
        return "Installation cancelled";

    if(!QDir().rename(installed,finalPath))
        return "Cannot activate installed voice";

    return QString();
}

}
