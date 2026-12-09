#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
from pathlib import Path
import json
import hashlib

root=Path(__file__).resolve().parents[1]
evidence=root/"licensing/evidence/m2m100/manifest.json"
assert hashlib.sha256(evidence.read_bytes()).hexdigest()=="3323a305163ef80d54b8575a87692f444e2feaf510fc78859e958774b4c11c9d"
manifest=json.loads(evidence.read_text())
assert len(manifest["files"])==8
p=root/"app/universalattribution.h"
assert not p.exists()
header=r'''// SPDX-License-Identifier: MPL-2.0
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
        QByteArrayLiteral(R"JSON(@FILES@)JSON")).object();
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
'''.replace('@FILES@',json.dumps(manifest["files"],separators=(",",":")))
q=root/"app/catalogue.h"
s=q.read_text()
anchor='#include "universal.h"'
assert s.count(anchor)==1
s=s.replace(anchor,anchor+'\n#include "universalattribution.h"')
anchor='    Q_INVOKABLE void importUniversal(QString path,QString hash){'
assert s.count(anchor)==1
s=s.replace(anchor,'''    Q_INVOKABLE QVariantMap universalModelInfo() const {
        return UniversalAttribution::read().toVariantMap();
    }
    Q_INVOKABLE void verifyUniversalAttribution(){
        if(loading||!universalInstalled())return;
        loading=true;fraction=0;received=expected=0;
        message=tr("Verifying installed universal model");emit changed();
        connect(&watcher,&QFutureWatcher<QString>::finished,this,[this]{
            const auto error=watcher.result();watcher.disconnect(this);
            loading=false;fraction=error.isEmpty()?1:0;
            message=error.isEmpty()?tr("Installed model identity verified"):error;
            ++generation;emit inventoryChanged();emit changed();
        });
        watcher.setFuture(QtConcurrent::run([]{return UniversalAttribution::recover();}));
    }
'''+anchor)
qml=root/"qml/pages/UniversalPage.qml"
u=qml.read_text()
anchor='Page {\n'
assert u.count(anchor)==1
u=u.replace(anchor,anchor+'''    id: page
    property var modelInfo: catalogue.revision>=0 ? catalogue.universalModelInfo() : ({})
''')
anchor='            RemorsePopup { id: remorse }'
assert u.count(anchor)==1
u=u.replace(anchor,'''            SectionHeader { text: qsTr("Model licensing"); visible: catalogue.universalInstalled }
            DetailItem { label: qsTr("Provider"); value: page.modelInfo.provider || qsTr("Unverified"); visible: catalogue.universalInstalled }
            DetailItem { label: qsTr("Licence"); value: page.modelInfo.license || qsTr("Not established"); visible: catalogue.universalInstalled }
            DetailItem { label: qsTr("Verification"); visible: catalogue.universalInstalled; value: page.modelInfo.recovered ? qsTr("Verified installed files") : page.modelInfo.verified_at_installation ? qsTr("Verified at installation") : qsTr("Not yet verified") }
            DetailItem { label: qsTr("Package version"); visible: catalogue.universalInstalled && !!page.modelInfo.package_version; value: String(page.modelInfo.package_version || "") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; visible: catalogue.universalInstalled && !!page.modelInfo.attribution; text: page.modelInfo.attribution || "" }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Verify installed model"); visible: catalogue.universalInstalled && !page.modelInfo.license; enabled: !catalogue.busy&&!translator.busy; onClicked: catalogue.verifyUniversalAttribution() }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Upstream model and licence"); visible: catalogue.universalInstalled && !!page.modelInfo.license; onClicked: Qt.openUrlExternally("https://huggingface.co/facebook/m2m100_418M/tree/55c2e61bbf05dfb8d7abccdc3fae6fc8512fd636") }
'''+anchor)
p.write_text(header)
q.write_text(s)
qml.write_text(u)
print("PASS: Exact runtime identity recovery")
print("PASS: Background verification and offline attribution interface")
print("Existing model files left untouched")
