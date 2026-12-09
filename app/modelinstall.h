// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QSaveFile>
#include <archive.h>
#include <archive_entry.h>
#include <memory>
#include <QCryptographicHash>
#include "modelattribution.h"
inline QString modelRoot() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/models"; }
inline bool validCode(const QString &s) { return QRegularExpression("^[a-zA-Z0-9-]{2,16}$").match(s).hasMatch(); }
inline QString installArchive(
    const QString &archivePath,
    const QString &from,
    const QString &to,
    const QJsonObject &attribution=QJsonObject()) {
    if(!validCode(from)||!validCode(to)||from==to)return "Invalid language pair";
    if(!QDir().mkpath(modelRoot()))return "Cannot create model directory";
    QTemporaryDir temp(modelRoot()+"/extract-XXXXXX");
    if(!temp.isValid())return "Cannot create temporary directory";
    std::unique_ptr<archive,decltype(&archive_read_free)> a(archive_read_new(),archive_read_free);
    archive_read_support_filter_gzip(a.get());
    archive_read_support_format_tar(a.get());
    if(archive_read_open_filename(a.get(),archivePath.toUtf8().constData(),65536)!=ARCHIVE_OK)return "Cannot open model archive";
    archive_entry *entry=nullptr;
    qint64 total=0;
    int count=0, rc=0;
    QString configDir;
    while((rc=archive_read_next_header(a.get(),&entry))==ARCHIVE_OK) {
        QString name=QString::fromUtf8(archive_entry_pathname(entry));
        if(name.startsWith("/")||name.contains('\\')||name.split('/').contains("..")||++count>1000)return "Unsafe archive path";
        if(archive_entry_symlink(entry)||archive_entry_hardlink(entry))return "Archive links are not allowed";
        QString dest=temp.path()+"/"+QDir::cleanPath(name);
        if(archive_entry_filetype(entry)==AE_IFDIR){if(!QDir().mkpath(dest))return "Cannot create directory";continue;}
        if(archive_entry_filetype(entry)!=AE_IFREG)return "Unsupported archive entry";
        qint64 size=archive_entry_size(entry);
        if(size<0||size>536870912||total+size>1073741824)return "Model archive exceeds size limit";
        total+=size;
        if(!QDir().mkpath(QFileInfo(dest).absolutePath()))return "Cannot create directory";
        if(QFileInfo::exists(dest))return "Duplicate archive entry";
        QFile out(dest);
        if(!out.open(QIODevice::WriteOnly))return "Cannot write model file";
        char buf[65536]; la_ssize_t n; qint64 written=0;
        while((n=archive_read_data(a.get(),buf,sizeof(buf)))>0){
            written+=n;if(written>size||out.write(buf,n)!=n)return "Model extraction failed";
        }
        if(n<0||written!=size)return "Truncated model file";
        out.close();
        if(QFileInfo(dest).fileName()=="config.intgemm8bitalpha.yml"){
            if(!configDir.isEmpty())return "Multiple model configurations";
            configDir=QFileInfo(dest).absolutePath();
        }
    }
    if(rc!=ARCHIVE_EOF||configDir.isEmpty())return "Compatible model configuration missing";
    // Generate our own config; never trust options supplied by the archive.
    QDir dir(configDir);
    auto models=dir.entryList(QStringList()<<"model*.intgemm*.bin"<<"model.intgemm.alphas.bin",QDir::Files);
    auto vocabs=dir.entryList(QStringList()<<"vocab*.spm",QDir::Files);
    auto lex=dir.entryList(QStringList()<<"lex*.bin",QDir::Files);
    const auto sourceVocabs=dir.entryList(QStringList()<<"srcvocab*.spm",QDir::Files);
    const auto targetVocabs=dir.entryList(QStringList()<<"trgvocab*.spm",QDir::Files);
    if(models.size()!=1||lex.size()>1)
        return "Unsupported model layout";

    const bool standardInt8 =
        models.at(0).endsWith(".intgemm8.bin");

    if(!standardInt8 && lex.size()!=1)
        return "Required model shortlist missing";
    QString sourceVocab,targetVocab;
    if(vocabs.size()==2 &&
       vocabs.contains("vocab.src.spm") &&
       vocabs.contains("vocab.trg.spm") &&
       sourceVocabs.isEmpty() &&
       targetVocabs.isEmpty()){

        sourceVocab="vocab.src.spm";
        targetVocab="vocab.trg.spm";

    }else if(vocabs.size()==1&&sourceVocabs.isEmpty()&&targetVocabs.isEmpty()){
        sourceVocab=targetVocab=vocabs.at(0);
    }else if(vocabs.isEmpty()&&sourceVocabs.size()==1&&targetVocabs.size()==1){
        sourceVocab=sourceVocabs.at(0);targetVocab=targetVocabs.at(0);
    }else return "Unsupported vocabulary layout";
    QString precision;
    if(models.at(0).endsWith(".intgemm.alphas.bin"))precision="int8shiftAlphaAll";
    else if(models.at(0).endsWith(".intgemm8.bin"))precision="int8";
    else return "Unsupported model precision";
    QRegularExpression safe("^[A-Za-z0-9._-]+$");
    // operator<< returns a reference to the temporary QStringList. In C++11
    // a range-for over that reference leaves a dangling container.
    QStringList filenames = {
        models.at(0), sourceVocab, targetVocab
    };

    if(!lex.isEmpty())
        filenames.append(lex.at(0));
    for(const QString &f : filenames) {
        if(!safe.match(f).hasMatch())return "Unsupported filename";
    }
    QString config="relative-paths: true\nmodels: ["+models[0]+"]\nvocabs: ["+sourceVocab+", "+targetVocab+"]\n"+(lex.isEmpty()?QString():QString("shortlist: ["+lex[0]+", false]\n"))+"beam-size: 1\nnormalize: 1.0\nword-penalty: 0\nmini-batch: 64\nmaxi-batch: 1000\nworkspace: 128\nmax-length-factor: 2.0\ngemm-precision: "+precision+"\nssplit-mode: paragraph\nmax-length-break: 128\nmini-batch-words: 1024\nalignment: soft\n";
    QSaveFile cfg(dir.filePath("config.intgemm8bitalpha.yml.bergamot.yml"));
    if(!cfg.open(QIODevice::WriteOnly)||cfg.write(config.toUtf8())!=config.toUtf8().size()||!cfg.commit())return "Cannot write model configuration";
    // Never publish archive-supplied attribution as
    // an Across-generated installation record.
    const QString attributionPath=
        dir.filePath("attribution.json");

    if(QFileInfo::exists(attributionPath))
        return "Unexpected archive attribution record";

    if(!attribution.isEmpty() &&
       !ModelAttribution::write(configDir,attribution))
        return "Cannot save installed model attribution";

    QString target=modelRoot()+"/"+from+"_"+to;
    if(QFileInfo::exists(target))return "Model directory already exists";
    if(!QDir().rename(configDir,target))return "Cannot publish model directory";
    if(configDir==temp.path())temp.setAutoRemove(false);
    return QString();
}

inline QString decompressMozilla(const QString &source,const QString &dest,qint64 size,const QByteArray &expected){
    if(size<=0||size>536870912)return "Invalid Mozilla decompressed size";
    std::unique_ptr<archive,decltype(&archive_read_free)> a(archive_read_new(),archive_read_free);
    if(!a)return "Cannot allocate decompressor";
    if(archive_read_support_filter_zstd(a.get())!=ARCHIVE_OK)return "Native Zstandard support unavailable";
    if(archive_read_support_format_raw(a.get())!=ARCHIVE_OK)return "Raw decompression unavailable";
    if(archive_read_open_filename(a.get(),source.toUtf8().constData(),65536)!=ARCHIVE_OK)return "Cannot open Zstandard model";
    archive_entry *entry=nullptr;
    if(archive_read_next_header(a.get(),&entry)!=ARCHIVE_OK)return "Cannot decompress Mozilla model";
    QSaveFile out(dest);
    if(!out.open(QIODevice::WriteOnly))return "Cannot write Mozilla model";
    QCryptographicHash hash(QCryptographicHash::Sha256);
    char buf[65536];la_ssize_t n;qint64 total=0;
    while((n=archive_read_data(a.get(),buf,sizeof(buf)))>0){
        total+=n;
        if(total>size||out.write(buf,n)!=n)return "Mozilla decompressed size exceeded";
        hash.addData(buf,int(n));
    }
    if(n<0||total!=size||hash.result().toHex()!=expected)return "Mozilla decompressed checksum mismatch";
    if(archive_read_next_header(a.get(),&entry)!=ARCHIVE_EOF)return "Unexpected Mozilla compressed content";
    if(!out.commit())return "Cannot commit Mozilla model file";
    return QString();
}
