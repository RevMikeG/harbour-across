// SPDX-License-Identifier: MPL-2.0
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QTextStream>
#include "voiceattribution.h"

int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    QTextStream out(stdout);
    if(argc!=2) { out<<"Usage: voice-attribution-test ARCHIVE\n"; return 2; }
    QTemporaryDir temp;
    if(!temp.isValid()) return 2;
    const QString id="piper-sv_SE-nst-medium";
    const QString root=temp.path()+"/"+id;
    int passed=0,failed=0;
    auto check=[&](bool ok,const QString &name) {
        out<<(ok?"PASS: ":"FAIL: ")<<name<<Qt::endl;
        if(ok)++passed;else ++failed;
    };
    auto extract=[&](){
        return VoiceInstall::extract(QString::fromLocal8Bit(argv[1]),temp.path(),id);
    };
    const auto m=VoiceAttribution::identity(id);
    check(!m.isEmpty(),"Known Swedish identity");
    check(!m.value("public_distribution_approved").toBool(true),"Private identity remains unapproved");
    check(VoiceAttribution::identity("unknown").isEmpty(),"Unknown identity rejected");
    const auto error=extract();
    check(error.isEmpty(),"Candidate installation");
    if(!error.isEmpty()){out<<error<<Qt::endl;return 1;}
    check(VoiceAttribution::readRecord(root,m).isEmpty(),"No verification before hashing");
    check(VoiceAttribution::verify(root,m).isEmpty(),"Original installed files verified");
    check(!VoiceAttribution::readRecord(root,m).isEmpty(),"Persistent record readable");
    check(VoiceInstall::verifyManifestFiles(root),"Sidecar does not invalidate archive manifest");
    check(QFileInfo::exists(VoiceAttribution::recordPath(root)),"Sidecar outside voice directory");
    auto wrong=m;wrong["model_sha256"]=QString(64,'0');
    check(VoiceAttribution::readRecord(root,wrong).isEmpty(),"Different trusted identity rejected");
    check(!VoiceAttribution::verify(root,wrong).isEmpty(),"Wrong model checksum rejected");
    check(!QFileInfo::exists(VoiceAttribution::recordPath(root)),"Failed verification invalidates record");
    check(VoiceAttribution::verify(root,m).isEmpty(),"Recovery after failed verification");
    QFile config(root+"/model.onnx.json");
    check(config.open(QIODevice::Append),"Open configuration for tamper test");
    check(config.write(" ")==1,"Modify configuration");
    config.close();
    check(VoiceAttribution::readRecord(root,m).isEmpty(),"Modified configuration invalidates cache");
    check(!VoiceAttribution::verify(root,m).isEmpty(),"Modified configuration checksum rejected");
    check(QDir(root).removeRecursively(),"Remove test installation");
    check(extract().isEmpty(),"Reinstall original archive");
    check(VoiceAttribution::verify(root,m).isEmpty(),"Reinstalled original verified");
    QFile model(root+"/model.onnx");
    bool modified=false;
    if(model.open(QIODevice::ReadWrite)){
        QByteArray b=model.read(1);
        if(b.size()==1&&model.seek(0)){
            b[0]=char(b.at(0)^1);
            modified=model.write(b)==1;
        }
        model.close();
    }
    check(modified,"Modify model without changing size");
    check(!VoiceAttribution::verify(root,m).isEmpty(),"Modified model checksum rejected");
    check(VoiceAttribution::readRecord(root,m).isEmpty(),"Tampered model has no verified record");
    check(QDir(root).removeRecursively(),"Remove tampered installation");
    check(extract().isEmpty(),"Restore exact original archive");
    check(VoiceAttribution::verify(root,m).isEmpty(),"Restored files verified");
    check(VoiceAttribution::invalidate(root),"Explicit invalidation succeeds");
    check(VoiceAttribution::readRecord(root,m).isEmpty(),"Invalidation removes cached verification");
    out<<"TOTAL PASSED: "<<passed<<"\nTOTAL FAILED: "<<failed<<"\n";
    return failed?1:0;
}
