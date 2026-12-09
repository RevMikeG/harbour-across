#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
from pathlib import Path
import json
import hashlib

root=Path(__file__).resolve().parents[1]
candidate=root/".build/model-release-audit/m2m100/v2-final"
evidence=root/"licensing/evidence/m2m100"
identity=json.loads((candidate/"candidate-identity.json").read_text())
v2="fae2e411299284f4eccfa30f81b476cebd26672adad754b9e6c7019ba6664206"
v1="b18cb343e7b996940407f00c5b437cd6248f796f4742bc14df16606a9d4a3137"
manifest_hash="7f0a4e2f459af68eb46ce4547ac9b488518e2dfa007a2a015e8ed167d512cfab"
legacy_hash="3323a305163ef80d54b8575a87692f444e2feaf510fc78859e958774b4c11c9d"
assert identity["archive"]=={"sha256":v2,"bytes":461593146}
assert identity["manifest_sha256"]==manifest_hash
assert identity["public_release_approved"] is False
with (candidate/"m2m100-418m-int8.tar.gz").open("rb") as f:
    assert hashlib.file_digest(f,"sha256").hexdigest()==v2
assert hashlib.sha256((candidate/"manifest.json").read_bytes()).hexdigest()==manifest_hash
assert hashlib.sha256((evidence/"manifest.json").read_bytes()).hexdigest()==legacy_hash

def replace(s,old,new):
    assert s.count(old)==1,old
    return s.replace(old,new)

p=root/"app/universal.h"
s=p.read_text()
anchor='inline QString universalRoot()'
assert s.count(anchor)==1
helper='''namespace UniversalIdentity {
inline QString v1Hash(){return "'''+v1+'''";}
inline QString v2Hash(){return "'''+v2+'''";}
inline QString legacyManifestHash(){return "'''+legacy_hash+'''";}
inline QString v2ManifestHash(){return "'''+manifest_hash+'''";}
inline qint64 archiveSize(const QString &hash){
    if(hash.toLower()==v1Hash())return 460871008;
    if(hash.toLower()==v2Hash())return 461593146;
    return -1;
}
inline bool permitted(const QString &hash){
    if(hash.toLower()==v1Hash())return true;
#ifdef ACROSS_INTERNAL_DEVELOPMENT
    if(hash.toLower()==v2Hash())return true;
#endif
    return false;
}
}
'''
s=s.replace(anchor,helper+anchor,1)
s=replace(s,'    if(QFileInfo::exists(universalRoot()))return "Remove the existing universal pack first";','''    if(!UniversalIdentity::permitted(expected))return "Universal archive identity not approved for this build";
    const bool v2=expected.toLower()==UniversalIdentity::v2Hash();
    if(QFileInfo::exists(universalRoot()))return "Remove the existing universal pack first";''')
s=replace(s,'    QCryptographicHash hash(QCryptographicHash::Sha256);','''    if(input.size()!=UniversalIdentity::archiveSize(expected))return "Universal archive size mismatch";
    QCryptographicHash hash(QCryptographicHash::Sha256);''')
s=replace(s,'    auto obj=QJsonDocument::fromJson(mf.readAll()).object();mf.close();','''    const QByteArray originalManifest=mf.readAll();mf.close();
    if(QCryptographicHash::hash(originalManifest,QCryptographicHash::Sha256).toHex()!=
        UniversalIdentity::legacyManifestHash().toLatin1())return "Original conversion manifest mismatch";
    auto obj=QJsonDocument::fromJson(originalManifest).object();''')
s=replace(s,'    auto files=obj.value("files").toObject();','''    auto files=obj.value("files").toObject();
    const auto runtimeFiles=files;
    if(v2){
        QFile distribution(temp.path()+"/manifest.json");
        if(!distribution.open(QIODevice::ReadOnly)||distribution.size()>1048576)return "Missing v2 distribution manifest";
        const QByteArray bytes=distribution.readAll();
        if(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=
            UniversalIdentity::v2ManifestHash().toLatin1())return "V2 distribution manifest mismatch";
        const auto doc=QJsonDocument::fromJson(bytes).object();
        if(doc.value("schema").toInt()!=2||
           doc.value("id").toString()!="m2m100-418m-int8-v2"||
           doc.value("source")!=obj.value("source")||
           doc.value("revision")!=obj.value("revision")||
           doc.value("license").toString()!="MIT"||
           doc.value("engine_version")!=obj.value("engine_version")||
           doc.value("quantization")!=obj.value("quantization")||
           doc.value("languages")!=obj.value("languages"))
            return "Unsupported v2 distribution manifest";
        files=doc.value("files").toObject();
        if(files.size()!=12)return "Incomplete v2 file manifest";
        for(auto it=runtimeFiles.begin();it!=runtimeFiles.end();++it)
            if(files.value(it.key())!=it.value())return "V2 runtime identity mismatch";
        for(const QString &name:QStringList{"lingua-experimental.json","LICENSE-M2M100","UPSTREAM-MODEL-CARD.md","ATTRIBUTION.md"})
            if(!files.contains(name))return "Missing v2 documentation";
    }''')
s=replace(s,'if(rel!="lingua-experimental.json"&&!files.contains(rel))return "Unlisted model file";','if(rel!="lingua-experimental.json"&&!(v2&&rel=="manifest.json")&&!files.contains(rel))return "Unlisted model file";')
s=replace(s,'    if(!QDir().rename(temp.path(),universalRoot()))return "Cannot publish universal pack";','''    QJsonObject record{
        {"schema",1},{"model","M2M-100 418M INT8"},
        {"provider","Facebook AI / Meta AI"},{"license","MIT"},
        {"revision",obj.value("revision")},{"archive_sha256",expected.toLower()},
        {"package_version",v2?2:1},
        {"verified_at_installation",true},
        {"public_distribution_approved",false},
        {"attribution","Copyright (c) Facebook, Inc. and its affiliates. Converted by Mike Green using CTranslate2 4.6.0 INT8."}
    };
    QSaveFile attribution(temp.path()+"/attribution.json");
    const auto data=QJsonDocument(record).toJson();
    if(!attribution.open(QIODevice::WriteOnly)||attribution.write(data)!=data.size()||!attribution.commit())
        return "Cannot save universal model attribution";
    if(!QDir().rename(temp.path(),universalRoot()))return "Cannot publish universal pack";''')
q=root/"app/catalogue.h"
c=q.read_text()
start=c.index('        loading=true;fraction=0;received=expected=0;message=tr("Checking GitHub model release')
end=c.index('    Q_INVOKABLE void removeUniversal()',start)
c=c[:start]+'''        loading=true;fraction=0;received=expected=0;emit changed();
        fetchUniversalAsset(
            "https://github.com/RevMikeG/lingua-models/releases/download/m2m100-418m-int8-v1/m2m100-418m-int8.tar.gz",
            UniversalIdentity::v1Hash(),
            UniversalIdentity::archiveSize(UniversalIdentity::v1Hash()));
    }
'''+c[end:]
# Write only after all anchors have been validated.
p.write_text(s)
q.write_text(c)
(evidence/"v2-candidate-identity.json").write_text(json.dumps(identity,indent=2,ensure_ascii=False)+"\n")
print("PASS: Pinned v1 download identity")
print("PASS: V2 candidate restricted to development builds")
print("PASS: Exact archive and manifest validation")
print("PASS: Persistent attribution for new imports")
print("Existing installations unchanged; public release still blocked")
