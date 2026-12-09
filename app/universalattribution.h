// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "universal.h"
#include <QDateTime>

namespace UniversalAttribution {
inline QJsonObject read(){
    QFile f(universalRoot()+"/attribution.json");
    if(QFileInfo(f).isSymLink() || !f.open(QIODevice::ReadOnly) ||
       f.size()>65536) return {};
    const auto obj=QJsonDocument::fromJson(f.readAll()).object();
    if(obj.value("schema").toInt()!=1 ||
       obj.value("revision").toString()!="55c2e61bbf05dfb8d7abccdc3fae6fc8512fd636" ||
       obj.value("license").toString()!="MIT") return {};
    const auto hash=obj.value("archive_sha256").toString();
    if(obj.value("recovered").toBool()){
        if(!obj.value("verified_installed_files").toBool())return {};
    }else if(!obj.value("verified_at_installation").toBool() ||
        UniversalIdentity::archiveSize(hash)<=0) return {};
    return obj;
}
inline QString recover(){
    const QString dir=universalRoot();
    const QFileInfo existing(dir+"/attribution.json");
    if(existing.exists()||existing.isSymLink())
        return "An attribution record already exists";
    if(!QFileInfo(dir).isDir()||QFileInfo(dir).isSymLink())
        return "Universal pack not installed";
    const auto expected=QJsonDocument::fromJson(
        QByteArrayLiteral(R"JSON({"config.json":{"sha256":"8f6496adfc930cbfecbe8281112197705c488fab47d34b4829b06d7f478909af","bytes":223},"model.bin":{"sha256":"a1826980fc5c037e69c7ac94fcb56c03001a66f380eb71863cc0a3879e71421b","bytes":490667752},"shared_vocabulary.json":{"sha256":"7eb5d0ff184c6095c7c10f9911c0aea492250abd12854f9c3d787c64b1c6397e","bytes":2796509},"tokenizer/added_tokens.json":{"sha256":"d90c37708272ca7f5b2b10a4635697f57c163a5e01bb3ae1a872f8b29e45e873","bytes":2006},"tokenizer/sentencepiece.bpe.model":{"sha256":"d8f7c76ed2a5e0822be39f0a4f95a55eb19c78f4593ce609e2edbc2aea4d380a","bytes":2423393},"tokenizer/special_tokens_map.json":{"sha256":"009ea667e0ca903c10dac22cf7ae3a3a0b173ff33f8c64154fddd8c043805622","bytes":1559},"tokenizer/tokenizer_config.json":{"sha256":"4dd6427e2067a1c9e873ed6bd17c7ddf6dc790ed72693f391d9d53ed45beecf8","bytes":19818},"tokenizer/vocab.json":{"sha256":"b6e77e474aeea8f441363aca7614317c06381f3eacfe10fb9856d5081d1074cc","bytes":3708092}})JSON")).object();
    const auto rootPath=QFileInfo(dir).canonicalFilePath();
    for(auto i=expected.begin();i!=expected.end();++i){
        const QFileInfo info(dir+"/"+i.key());
        const auto meta=i.value().toObject();
        if(!info.isFile()||info.isSymLink()||
           !info.canonicalFilePath().startsWith(rootPath+"/")||
           info.size()!=qint64(meta.value("bytes").toDouble()))
            return "Installed file identity mismatch: "+i.key();
        QFile f(info.absoluteFilePath());
        QCryptographicHash hash(QCryptographicHash::Sha256);
        if(!f.open(QIODevice::ReadOnly)||!hash.addData(&f)||
           hash.result().toHex()!=meta.value("sha256").toString().toLatin1())
            return "Installed file checksum mismatch: "+i.key();
    }
    QFile historical(dir+"/lingua-experimental.json");
    if(QFileInfo(historical).isSymLink()||!historical.open(QIODevice::ReadOnly)||
       historical.size()>1048576||
       QCryptographicHash::hash(historical.readAll(),QCryptographicHash::Sha256).toHex()!=
           UniversalIdentity::legacyManifestHash().toLatin1())
        return "Original conversion manifest mismatch";
    // Runtime identity is known; the original archive identity is not.
    QJsonObject obj{
        {"schema",1},{"model","M2M-100 418M INT8"},
        {"provider","Facebook AI / Meta AI"},{"license","MIT"},
        {"revision","55c2e61bbf05dfb8d7abccdc3fae6fc8512fd636"},
        {"recovered",true},{"verified_installed_files",true},
        {"recovered_at",QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
        {"attribution","Copyright (c) Facebook, Inc. and its affiliates. Converted by Mike Green using CTranslate2 4.6.0 INT8."}
    };
    QSaveFile out(dir+"/attribution.json");
    out.setDirectWriteFallback(false);
    const auto data=QJsonDocument(obj).toJson();
    if(!out.open(QIODevice::WriteOnly)||out.write(data)!=data.size()||!out.commit())
        return "Cannot save recovered attribution";
    return {};
}
}
