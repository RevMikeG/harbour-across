// SPDX-License-Identifier: MPL-2.0
#include "recognitionapproval.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDir>
#include <QDebug>
#include <QSet>
#include <QThread>
#include <cstdio>

using namespace RecognitionApproval;
static int passed=0,failed=0;
static void check(bool ok,const QString &name){
    if(ok)++passed;else ++failed;
    qInfo().noquote()<<(ok?"PASS:":"FAIL:")<<name;
}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    if(argc!=3){qCritical()<<"Usage: recognition-approval-test WHISPER_DIRECTORY TESSDATA_DIRECTORY";return 2;}
    QTemporaryDir temp;
    if(!temp.isValid())return 2;
    const QString whisper=QString::fromLocal8Bit(argv[1]);
    const QString tess=QString::fromLocal8Bit(argv[2]);
    check(models().size()==51,"Compiled inventory size");
    check(find("whisper","unknown").isEmpty(),"Unknown Whisper ID rejected");
    check(find("tesseract","unknown").isEmpty(),"Unknown OCR ID rejected");
    check(find("unknown","eng").isEmpty(),"Unknown engine rejected");
    check(find("tesseract","../eng").isEmpty(),"Traversal ID rejected");
    check(find("whisper","eng").isEmpty(),"Cross-engine ID rejected");
    QSet<QString> keys;
    int speechCount=0,ocrCount=0;
    for(const auto &v:models()){
        const auto m=v.toObject();
        const QString engine=m.value("engine").toString(),id=m.value("id").toString();
        const QString name=m.value("filename").toString();
        const QString label=engine+"/"+id;
        const bool speech=engine=="whisper";
        if(speech)++speechCount;else if(engine=="tesseract")++ocrCount;
        const auto size=qint64(m.value("size").toDouble());
        const auto hash=m.value("sha256").toString().toLatin1();
        check(!keys.contains(label),label+" unique identity");keys.insert(label);
        check(find(engine,id)==m,label+" lookup");
        check(matches(m,name,size,hash),label+" approved identity");
        check(!matches(m,name,size+1,hash),label+" wrong size rejected");
        check(!matches(m,name+"x",size,hash),label+" wrong filename rejected");
        check(!matches(m,name,size,QByteArray(64,'0')),label+" wrong hash rejected");
        check(m.value("license").toString()==(speech?"MIT":"Apache-2.0"),label+" licence");
        check(m.value("revision").toString()==(speech?"5359861c739e955e79d9a303bcbc70fb988958b1":"65727574dfcd264acbb0c3e07860e4e9e9b22185"),label+" revision");
        check(m.value("url").toString().startsWith("https://")&&m.value("url").toString().contains(m.value("revision").toString()),label+" pinned HTTPS download");
        check(!m.value("provider").toString().isEmpty()&&!m.value("attribution").toString().isEmpty(),label+" attribution metadata");
        const QString dir=temp.path()+"/"+engine;
        QDir().mkpath(dir);
        const QString target=dir+"/"+name;
        const QString source=(speech?whisper:tess)+"/"+name;
        if(!QFile::copy(source,target)){check(false,label+" fixture copy");continue;}
        check(regularModel(target,m),label+" exact file size");
        check(readRecord(target,m).isEmpty(),label+" legacy file has no attribution");
        check(information(engine,id,target,true).value("verification").toString().isEmpty(),label+" legacy file remains unverified");
        check(verify(target,m).isEmpty(),label+" actual SHA-256 recovery");
        check(readRecord(target,m).value("verification").toString()=="recovered",label+" recovered record");
        check(information(engine,id,target,true).value("verified_at").toString().size()>0,label+" persistent verification timestamp");
        check(writeRecord(target,m,false),label+" installation record creation");
        check(readRecord(target,m).value("verification").toString()=="installation",label+" installation record reload");
        // Deliberately alter one byte without changing the file length.
        const QDateTime originalTime=QFileInfo(target).lastModified();
        QFile f(target);
        bool changed=f.open(QIODevice::ReadWrite);
        if(changed){
            QByteArray b=f.read(1);
            changed=b.size()==1&&f.seek(0);
            if(changed){b[0]=char(static_cast<unsigned char>(b[0])^1);changed=f.write(b)==1;}
            f.close();
        }
        check(changed&&QFileInfo(target).size()==size,label+" same-size corruption fixture");
        bool restored=f.open(QIODevice::ReadWrite);
        if(restored){
            restored=f.setFileTime(originalTime,QFileDevice::FileModificationTime);
            f.close();
        }
        check(restored&&QFileInfo(target).lastModified()==originalTime,label+" original timestamp restored");
        check(readRecord(target,m).value("verification").toString()=="installation",label+" stale record reproduced before explicit verification");
        check(!verify(target,m).isEmpty(),label+" same-size corruption rejected");
        check(!QFileInfo::exists(recordPath(target))&&readRecord(target,m).isEmpty(),label+" stale record invalidated by failed verification");
        check(f.open(QIODevice::ReadWrite)&&f.resize(size-1),label+" truncated fixture");
        f.close();
        check(!verify(target,m).isEmpty(),label+" truncated model rejected");
        QFile::remove(target);
        check(!regularModel(target,m),label+" removed file rejected");
        check(QFile::link(QFileInfo(source).absoluteFilePath(),target),label+" symlink fixture");
        check(!regularModel(target,m)&&!verify(target,m).isEmpty(),label+" symlink rejected");
        QFile::remove(target);
    }
    check(speechCount==2,"Two Whisper identities");
    check(ocrCount==49,"49 OCR identities");
    std::printf("TOTAL PASSED: %d\nTOTAL FAILED: %d\n",passed,failed);
    return failed?1:0;
}
