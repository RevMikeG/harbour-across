// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "voiceapproval.h"
#include "voiceinstall.h"
#include <QSaveFile>
#include <QDateTime>
#include <QFileInfo>

namespace VoiceAttribution {
inline QJsonObject identity(const QString &id) {
    for(const auto &v:VoiceApproval::approvals()) {
        auto m=v.toObject();
        if(m.value("id").toString()==id) {
            m["public_distribution_approved"]=true;
            return m;
        }
    }
    if(id!="piper-sv_SE-nst-medium") return {};
    return QJsonObject{
        {"id",id},{"engine","piper-vits"},
        {"creator","KBLab, National Library of Sweden"},
        {"license","CC0-1.0 (creator repository)"},
        {"source_revision","b24ce95d95681edae23794776514f610aa3116db"},
        {"model_sha256","df011f56825a59dd1efc080c38a65a1ef70407e60f63050e9246f43a3d7e471e"},
        {"config_sha256","14f349e8e9ef7734c77a24d63bbb28cec50404d6d4d3d0e7fa4b4c3a20ffa8c1"},
        {"attribution",QJsonArray{"KBLab, National Library of Sweden","Faton Rekathati, Swedish Speech Synthesis (24 May 2023)"}},
        {"public_distribution_approved",false},
        {"qualification","Original release binaries match. Separate ONNX redistribution permission remains under review."}
    };
}
inline QString recordPath(const QString &root) { return root+".attribution.json"; }
inline bool invalidate(const QString &root) {
    const QFileInfo f(recordPath(root));
    return (!f.exists()&&!f.isSymLink()) || QFile::remove(recordPath(root));
}
inline QJsonObject fingerprint(const QString &root) {
    if(!QFileInfo(root).isDir()||QFileInfo(root).isSymLink()||
       VoiceInstall::engine(root)!="piper-vits") return {};
    QJsonObject out;
    for(const auto &name:QStringList{"model.onnx","model.onnx.json","across-voice.json"}) {
        const QFileInfo f(root+"/"+name);
        if(!f.isFile()||f.isSymLink()||f.size()<=0) return {};
        out[name]=QJsonObject{{"size",double(f.size())},
            {"modified",f.lastModified().toUTC().toString(QStringLiteral("yyyy-MM-ddTHH:mm:ss.zzz'Z'"))}};
    }
    return out;
}
inline QString verify(const QString &root,const QJsonObject &m) {
    if(m.isEmpty()||QFileInfo(root).fileName()!=m.value("id").toString())
        return "Unknown voice identity";
    if(!invalidate(root)) return "Cannot invalidate previous attribution";
    const auto before=fingerprint(root);
    if(before.isEmpty()||!VoiceInstall::valid(root)) return "Invalid installed voice";
    for(const auto &name:QStringList{"model.onnx","model.onnx.json"}) {
        QFile f(root+"/"+name);
        QCryptographicHash hash(QCryptographicHash::Sha256);
        if(!f.open(QIODevice::ReadOnly)||!hash.addData(&f))
            return "Cannot read installed voice";
        const QString key=name=="model.onnx"?"model_sha256":"config_sha256";
        if(hash.result().toHex()!=m.value(key).toString().toLatin1())
            return "Installed voice checksum mismatch";
    }
    if(before!=fingerprint(root)) return "Voice changed during verification";
    QJsonObject record{{"schema",1},{"identity",m},{"fingerprint",before},
        {"verification","recovered"},{"verified_at",QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}};
    QSaveFile f(recordPath(root)); f.setDirectWriteFallback(false);
    const QByteArray bytes=QJsonDocument(record).toJson();
    if(!f.open(QIODevice::WriteOnly)||f.write(bytes)!=bytes.size()||!f.commit())
        return "Cannot save voice attribution";
    return {};
}
inline QJsonObject readRecord(const QString &root,const QJsonObject &m) {
    if(m.isEmpty())return {};
    const auto current=fingerprint(root);
    if(current.isEmpty())return {};
    QFile f(recordPath(root));
    if(QFileInfo(f).isSymLink()||!f.open(QIODevice::ReadOnly)||f.size()>65536)return {};
    const auto r=QJsonDocument::fromJson(f.readAll()).object();
    if(r.value("schema").toInt()!=1||r.value("identity").toObject()!=m||
       r.value("fingerprint").toObject()!=current||r.value("verification").toString()!="recovered"||
       !QDateTime::fromString(r.value("verified_at").toString(),Qt::ISODate).isValid())return {};
    return r;
}
}
