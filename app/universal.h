// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once
#include "modelinstall.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QCryptographicHash>
#include <QTemporaryDir>
#include <QDirIterator>
#include <functional>
inline QString universalRoot(){return modelRoot()+"/universal-m2m100";}
inline QStringList universalCodes(){
    QFile manifest(universalRoot()+"/lingua-experimental.json");
    if(!manifest.open(QIODevice::ReadOnly)||manifest.size()>1048576)return {};
    auto obj=QJsonDocument::fromJson(manifest.readAll()).object();
    if(obj.value("source").toString()!="facebook/m2m100_418M"||obj.value("engine_version").toString()!="4.6.0"||obj.value("quantization").toString()!="int8")return {};
    const QStringList required={"model.bin","config.json","tokenizer/sentencepiece.bpe.model"};
    for(const QString &p:required)if(!QFileInfo(universalRoot()+"/"+p).isReadable())return {};
    QStringList codes;
    for(auto v:obj.value("languages").toArray()){QString s=v.toString();if(validCode(s)&&!codes.contains(s))codes.append(s);}
    return codes.size()==100?codes:QStringList();
}
inline QString installUniversal(QString path,QString expected,std::function<void(QString,double)> progress={}){
    if(!QRegularExpression("^[a-fA-F0-9]{64}$").match(expected).hasMatch())return "Enter the archive SHA-256 from a trusted source";
    if(QFileInfo::exists(universalRoot()))return "Remove the existing universal pack first";
    if(!QDir().mkpath(modelRoot()))return "Cannot create model storage";
    QFile input(path);
    if(!input.open(QIODevice::ReadOnly)||input.size()<=0||input.size()>1073741824)return "Cannot open universal archive or size exceeds limit";
    QCryptographicHash hash(QCryptographicHash::Sha256);
    while(!input.atEnd()){
        QByteArray chunk=input.read(1048576);
        if(chunk.isEmpty())return "Cannot read universal archive";
        hash.addData(chunk);
        if(progress)progress("Verifying archive",double(input.pos())/input.size());
    }
    if(hash.result().toHex()!=expected.toLatin1().toLower())return "Universal archive SHA-256 mismatch";
    if(!input.seek(0))return "Cannot rewind archive";
    QTemporaryDir temp(modelRoot()+"/universal-stage-XXXXXX");
    if(!temp.isValid())return "Cannot create staging directory";
    std::unique_ptr<archive,decltype(&archive_read_free)> a(archive_read_new(),archive_read_free);
    archive_read_support_filter_gzip(a.get());archive_read_support_format_tar(a.get());
    if(archive_read_open_fd(a.get(),input.handle(),65536)!=ARCHIVE_OK)return "Cannot open universal archive";
    archive_entry *entry=nullptr;int rc=0,count=0;qint64 total=0;
    const QString prefix="m2m100-418m-int8/";
    while((rc=archive_read_next_header(a.get(),&entry))==ARCHIVE_OK){
        QString name=QString::fromUtf8(archive_entry_pathname(entry));
        if(++count>128||archive_entry_symlink(entry)||archive_entry_hardlink(entry))return "Unsafe universal archive";
        if(name=="m2m100-418m-int8"||name==prefix){if(archive_entry_filetype(entry)!=AE_IFDIR)return "Invalid archive root";continue;}
        if(!name.startsWith(prefix))return "Unexpected archive root";
        name=name.mid(prefix.size());
        if(name.isEmpty()||name.startsWith("/")||name.contains('\\')||name.split('/').contains("..")||name.split('/').contains("."))return "Unsafe archive path";
        QString dest=temp.path()+"/"+name;
        if(archive_entry_filetype(entry)==AE_IFDIR){if(!QDir().mkpath(dest))return "Cannot create folder";continue;}
        qint64 size=archive_entry_size(entry);
        if(archive_entry_filetype(entry)!=AE_IFREG||size<0||size>805306368||total+size>1073741824||QFileInfo::exists(dest))return "Invalid universal archive entry";
        total+=size;
        if(!QDir().mkpath(QFileInfo(dest).absolutePath()))return "Cannot create folder";
        QFile out(dest);if(!out.open(QIODevice::WriteOnly))return "Cannot write model";
        char buf[65536];la_ssize_t n;qint64 written=0;
        while((n=archive_read_data(a.get(),buf,sizeof(buf)))>0){written+=n;if(written>size||out.write(buf,n)!=n)return "Universal extraction failed";if(progress)progress("Extracting model",qMin(0.99,double(archive_filter_bytes(a.get(),-1))/input.size()));}
        if(n<0||written!=size)return "Truncated universal archive";
    }
    if(rc!=ARCHIVE_EOF)return "Invalid universal archive";
    QFile mf(temp.path()+"/lingua-experimental.json");
    if(!mf.open(QIODevice::ReadOnly)||mf.size()>1048576)return "Missing universal manifest";
    auto obj=QJsonDocument::fromJson(mf.readAll()).object();mf.close();
    if(obj.value("source").toString()!="facebook/m2m100_418M"||obj.value("engine_version").toString()!="4.6.0"||obj.value("quantization").toString()!="int8")return "Unsupported universal model";
    QStringList codes;
    for(auto v:obj.value("languages").toArray()){QString code=v.toString();if(!validCode(code)||codes.contains(code))return "Invalid universal language manifest";codes.append(code);}
    if(codes.size()!=100)return "Incomplete universal language manifest";
    auto files=obj.value("files").toObject();
    const QStringList required={"model.bin","config.json","tokenizer/sentencepiece.bpe.model"};
    for(const QString &p:required)if(!files.contains(p))return "Missing required model file";
    qint64 verified=0,verifyTotal=0;
    for(auto v:files)verifyTotal+=qint64(v.toObject().value("bytes").toDouble());
    for(auto it=files.begin();it!=files.end();++it){
        QString rel=it.key();
        if(rel.isEmpty()||rel.startsWith("/")||rel.contains('\\')||rel.split('/').contains("..")||rel.split('/').contains("."))return "Unsafe manifest path";
        QFile file(temp.path()+"/"+rel);auto info=it.value().toObject();
        if(!file.open(QIODevice::ReadOnly)||file.size()!=qint64(info.value("bytes").toDouble()))return "Model file size mismatch";
        QCryptographicHash h(QCryptographicHash::Sha256);
        while(!file.atEnd()){
            QByteArray chunk=file.read(1048576);
            if(chunk.isEmpty())return "Cannot read model file";
            h.addData(chunk);verified+=chunk.size();
            if(progress)progress("Verifying model files",verifyTotal>0?double(verified)/verifyTotal:0);
        }
        if(h.result().toHex()!=info.value("sha256").toString().toLatin1().toLower())return "Model file checksum mismatch";
    }
    QDirIterator iter(temp.path(),QDir::Files|QDir::NoSymLinks,QDirIterator::Subdirectories);
    while(iter.hasNext()){QString rel=QDir(temp.path()).relativeFilePath(iter.next());if(rel!="lingua-experimental.json"&&!files.contains(rel))return "Unlisted model file";}
    if(!QDir().rename(temp.path(),universalRoot()))return "Cannot publish universal pack";
    temp.setAutoRemove(false);return {};
}
