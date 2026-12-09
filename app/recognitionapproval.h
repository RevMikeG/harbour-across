// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "recognitionallowlist.generated.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QDateTime>
#include <QVariantMap>
#include <QRegularExpression>

namespace RecognitionApproval {
inline const QJsonArray &models(){
    static const QJsonArray entries=QJsonDocument::fromJson(
        QByteArray::fromBase64(QByteArray(recognitionAllowlistBase64))).array();
    return entries;
}
inline QJsonObject find(const QString &engine,const QString &id){
    for(const auto &v:models()){
        const auto m=v.toObject();
        if(m.value("engine").toString()==engine&&m.value("id").toString()==id)
            return m;
    }
    return {};
}
inline bool matches(const QJsonObject &m,const QString &filename,
                    qint64 size,const QByteArray &sha256){
    return !m.isEmpty()&&size>0&&m.value("filename").toString()==filename&&
        qint64(m.value("size").toDouble())==size&&
        m.value("sha256").toString().toLatin1()==sha256;
}
inline QString recordPath(const QString &path){return path+".attribution.json";}
inline bool regularModel(const QString &path,const QJsonObject &m){
    const QFileInfo f(path);
    return !m.isEmpty()&&f.isFile()&&!f.isSymLink()&&
        f.fileName()==m.value("filename").toString()&&
        f.size()==qint64(m.value("size").toDouble());
}
inline bool writeRecord(const QString &path,const QJsonObject &m,bool recovered){
    if(!regularModel(path,m))return false;
    const QFileInfo info(path);
    if(QFileInfo(recordPath(path)).isSymLink())return false;
    QJsonObject record=m;
    record["schema"]=1;
    record["verification"]=recovered?"recovered":"installation";
    record["verified_at"]=QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    record["file_modified"]=info.lastModified().toUTC().toString(QStringLiteral("yyyy-MM-ddTHH:mm:ss.zzz'Z'"));
    QSaveFile f(recordPath(path));f.setDirectWriteFallback(false);
    const QByteArray bytes=QJsonDocument(record).toJson();
    return f.open(QIODevice::WriteOnly)&&f.write(bytes)==bytes.size()&&f.commit();
}
inline QString verify(const QString &path,const QJsonObject &m){
    if(m.isEmpty()||path.isEmpty()||QFileInfo(path).fileName()!=m.value("filename").toString())
        return "Unknown recognition model identity";
    const QString sidecar=recordPath(path);
    const QFileInfo previous(sidecar);
    if((previous.exists()||previous.isSymLink())&&!QFile::remove(sidecar))
        return "Cannot invalidate previous model attribution";
    if(!regularModel(path,m))return "Installed model size or filename mismatch";
    const QFileInfo before(path);
    QFile f(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if(!f.open(QIODevice::ReadOnly)||!hash.addData(&f))
        return "Cannot read installed model";
    if(!matches(m,before.fileName(),f.size(),hash.result().toHex()))
        return "Installed model checksum mismatch";
    const QFileInfo after(path);
    if(!regularModel(path,m)||before.lastModified()!=after.lastModified())
        return "Installed model changed during verification";
    if(!writeRecord(path,m,true))return "Cannot save model attribution";
    return {};
}
inline QJsonObject readRecord(const QString &path,const QJsonObject &m){
    if(!regularModel(path,m))return {};
    QFile f(recordPath(path));
    if(QFileInfo(f).isSymLink()||!f.open(QIODevice::ReadOnly)||f.size()>65536)
        return {};
    const auto record=QJsonDocument::fromJson(f.readAll()).object();
    if(record.value("schema").toInt()!=1)return {};
    for(auto i=m.begin();i!=m.end();++i)
        if(record.value(i.key())!=i.value())return {};
    const QString verification=record.value("verification").toString();
    if(verification!="installation"&&verification!="recovered")return {};
    if(record.value("file_modified").toString()!=
        QFileInfo(path).lastModified().toUTC().toString(QStringLiteral("yyyy-MM-ddTHH:mm:ss.zzz'Z'")))
        return {};
    if(!QDateTime::fromString(record.value("verified_at").toString(),Qt::ISODate).isValid())
        return {};
    return record;
}
inline QVariantMap information(const QString &engine,const QString &id,
                               const QString &path,bool installed){
    auto m=find(engine,id);
    if(m.isEmpty())return {};
    auto out=m.toVariantMap();
    out["installed"]=installed;
    const auto record=installed?readRecord(path,m):QJsonObject();
    out["verification"]=record.value("verification").toString();
    out["verified_at"]=record.value("verified_at").toString();
    return out;
}
}
