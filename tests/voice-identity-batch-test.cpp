// SPDX-License-Identifier: MPL-2.0
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QTextStream>
#include "voiceattribution.h"

int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    QTextStream out(stdout);
    if(argc!=2) { out<<"Usage: voice-identity-batch-test CANDIDATE_DIRECTORY\n"; return 2; }
    const QDir archives(QString::fromLocal8Bit(argv[1]));
    const QStringList ids{
        "piper-en_GB-cori-original-medium","piper-en_GB-cori-high",
        "piper-en_US-kristin-medium","piper-en_US-norman-medium",
        "piper-en_US-john-medium","piper-en_US-ljspeech-medium",
        "piper-en_US-ljspeech-high","piper-sv_SE-nst-medium",
        "piper-de_DE-thorsten_cc0-medium",
        "piper-it_IT-serena-medium"
    };
    int passed=0,failed=0;
    auto check=[&](bool ok,const QString &name){
        out<<(ok?"PASS: ":"FAIL: ")<<name<<"\n";out.flush();
        if(ok)++passed;else ++failed;
        return ok;
    };
    check(VoiceApproval::approvals().isEmpty(),"Public allowlist empty");
    check(VoiceAttribution::identity("piper-en_US-bryce-medium").isEmpty(),"Held Bryce identity excluded");
    check(VoiceAttribution::identity("unknown").isEmpty(),"Unknown voice excluded");
    for(const auto &id:ids) {
        out<<"=== "<<id<<" ===\n";out.flush();
        QTemporaryDir temp;
        if(!temp.isValid())return 2;
        const QString root=temp.path()+"/"+id;
        const auto identity=VoiceAttribution::identity(id);
        if(!check(!identity.isEmpty()&&identity.value("id").toString()==id,"Trusted identity found"))continue;
        check(identity.value("public_distribution_approved").isBool()&&!identity.value("public_distribution_approved").toBool(),"Private identity only");
        const QString error=VoiceInstall::extract(archives.absoluteFilePath(id+".tar.bz2"),temp.path(),id);
        if(!check(error.isEmpty(),"Candidate extraction")){out<<error<<"\n";continue;}
        check(VoiceAttribution::readRecord(root,identity).isEmpty(),"Initially unverified");
        check(VoiceAttribution::verify(root,identity).isEmpty(),"Exact installed file verification");
        check(!VoiceAttribution::readRecord(root,identity).isEmpty(),"Persistent record readable");
        check(VoiceInstall::verifyManifestFiles(root),"Archive manifest remains valid");
        QFile config(root+"/model.onnx.json");
        bool changed=false;
        if(config.open(QIODevice::Append)){changed=config.write(" ")==1;config.close();}
        check(changed,"Configuration tamper fixture written");
        check(VoiceAttribution::readRecord(root,identity).isEmpty(),"Tampering invalidates cached record");
        check(!VoiceAttribution::verify(root,identity).isEmpty(),"Modified configuration rejected");
        check(!QFileInfo::exists(VoiceAttribution::recordPath(root)),"Failed verification removes record");
    }
    out<<"TOTAL PASSED: "<<passed<<"\nTOTAL FAILED: "<<failed<<"\n";
    return failed||passed!=113?1:0;
}
