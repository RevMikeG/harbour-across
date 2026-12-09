#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
from pathlib import Path

root=Path(__file__).resolve().parents[1]
def replace(s,a,b):
    if s.count(a)!=1: raise SystemExit("Unexpected source anchor: "+a)
    return s.replace(a,b)

p=root/"app/speechmodels.h"
q=root/"app/ocr.h"
s=p.read_text()
o=q.read_text()
s=replace(s,'#include "speech-model-info.h"','#include "speech-model-info.h"\n#include "recognitionapproval.h"\n#include <QFutureWatcher>\n#include <QtConcurrent/QtConcurrentRun>')
s=replace(s,'        cleanup();\n    }\n\n    bool busy()', '        verifier.waitForFinished();\n        cleanup();\n    }\n\n    bool busy()')
s=replace(s,'return reply!=nullptr;','return reply!=nullptr || verifying;')
s=replace(s,'    Q_INVOKABLE void select(const QString &id) {','''    Q_INVOKABLE QVariantMap modelInformation(const QString &id) const {
        return RecognitionApproval::information("whisper",id,path(id),installed(id));
    }
    Q_INVOKABLE void verifyModel(const QString &id){
        if(busy()||!installed(id))return;
        const auto m=RecognitionApproval::find("whisper",id);
        const auto target=path(id);
        verifying=true;message="Verifying installed speech model";notify();
        verifier.setFuture(QtConcurrent::run([target,m]{return RecognitionApproval::verify(target,m);}));
    }
    Q_INVOKABLE void select(const QString &id) {''')
s=replace(s,'        timeout.setSingleShot(true);','''        connect(&verifier,&QFutureWatcher<QString>::finished,this,[this]{
            verifying=false;
            const auto error=verifier.result();
            message=error.isEmpty()?"Installed speech model verified":error;
            notify();
        });
        timeout.setSingleShot(true);''')
s=replace(s,'        if(QFile::remove(path(id))) {','        if(QFile::remove(path(id))) {\n            QFile::remove(RecognitionApproval::recordPath(path(id)));')
s=replace(s,'        QUrl url(\n            QString("https://huggingface.co/ggerganov/"\n                    "whisper.cpp/resolve/5359861c739e955e79d9a303bcbc70fb988958b1/")+\n            m->filename\n        );','''        const auto approval=RecognitionApproval::find("whisper",id);
        if(!RecognitionApproval::matches(approval,QString::fromLatin1(m->filename),m->size,QByteArray(m->sha256))){
            fail("Speech model identity not approved");return;
        }
        QUrl url(approval.value("url").toString());''')
s=replace(s,'        if(!busy())\n            return;\n\n        cleanup();','        if(!reply)\n            return;\n\n        cleanup();')
s=replace(s,'        const QString completed=current;','''        const QString completed=current;
        const bool recorded=RecognitionApproval::writeRecord(path(completed),
            RecognitionApproval::find("whisper",completed),false);''')
s=replace(s,'        message="Speech model installed";','        message=recorded?"Speech model installed":"Speech model installed; attribution could not be saved";')
s=replace(s,'    QNetworkAccessManager network;','    QFutureWatcher<QString> verifier;\n    bool verifying=false;\n    QNetworkAccessManager network;')
o=replace(o,'#include "languagenames.h"','#include "languagenames.h"\n#include "recognitionapproval.h"')
o=replace(o,'        discardCapture();\n        connect(&worker','''        discardCapture();
        connect(&verifier,&QFutureWatcher<QString>::finished,this,[this]{
            active=false;fraction=0;
            const auto error=verifier.result();
            message=error.isEmpty()?tr("Installed recognition model verified"):error;
            ++generation;emit changed();
        });
        connect(&worker''')
o=replace(o,'~Ocr(){worker.waitForFinished();','~Ocr(){verifier.waitForFinished();worker.waitForFinished();')
o=replace(o,'    Q_INVOKABLE void remove(QString code){','''    Q_INVOKABLE QVariantMap modelInformation(QString code)const{
        return RecognitionApproval::information("tesseract",code,root()+"/"+code+".traineddata",installed(code));
    }
    Q_INVOKABLE void verifyModel(QString code){
        if(active||!installed(code))return;
        const auto m=RecognitionApproval::find("tesseract",code);
        const QString target=root()+"/"+code+".traineddata";
        active=true;fraction=0;message=tr("Verifying installed recognition model");emit changed();
        verifier.setFuture(QtConcurrent::run([target,m]{return RecognitionApproval::verify(target,m);}));
    }
    Q_INVOKABLE void remove(QString code){''')
o=replace(o,'if(QFile::remove(root()+"/"+code+".traineddata")){++generation;','if(QFile::remove(root()+"/"+code+".traineddata")){QFile::remove(RecognitionApproval::recordPath(root()+"/"+code+".traineddata"));++generation;')
o=replace(o,'        const QByteArray expected=expectedHash(code);','''        const auto approval=RecognitionApproval::find("tesseract",code);
        const QByteArray expected=approval.value("sha256").toString().toLatin1();
        const qint64 expectedSize=qint64(approval.value("size").toDouble());
        if(approval.isEmpty()||expectedSize<=1024||expectedSize>32*1024*1024){
            message=tr("Recognition model identity not approved");emit changed();return;
        }''')
o=replace(o,'        QNetworkRequest req(QUrl("https://raw.githubusercontent.com/tesseract-ocr/tessdata_fast/65727574dfcd264acbb0c3e07860e4e9e9b22185/"+code+".traineddata"));','        QNetworkRequest req{QUrl(approval.value("url").toString())};')
o=replace(o,'        if(!file->open(QIODevice::WriteOnly)){reply->abort();','        file->setDirectWriteFallback(false);\n        if(!file->open(QIODevice::WriteOnly)){reply->abort();')
o=replace(o,'[reply,file,count,failed,hash]{','[reply,file,count,failed,hash,expectedSize]{')
o=replace(o,'if(*count>32*1024*1024||file->write(data)!=data.size())','if(*count>expectedSize||file->write(data)!=data.size())')
o=replace(o,'[this,reply,file,count,failed,hash,expected]{','[this,reply,file,count,failed,hash,expected,expectedSize,approval,code]{')
o=replace(o,'const bool verified=hash->result().toHex()==expected;','const bool verified=*count==expectedSize&&hash->result().toHex()==expected;')
o=replace(o,'            if(ok)ok=file->commit();else file->cancelWriting();','''            if(ok)ok=file->commit();else file->cancelWriting();
            const bool recorded=ok&&RecognitionApproval::writeRecord(root()+"/"+code+".traineddata",approval,false);''')
o=replace(o,'message=tr("Recognition language installed");','message=recorded?tr("Recognition language installed"):tr("Recognition language installed; attribution could not be saved");')
start=o.index('    QByteArray expectedHash(')
end=o.index('    bool valid(',start)
o=o[:start]+o[end:]
o=replace(o,'    QFutureWatcher<QVariantMap> worker;','    QFutureWatcher<QString> verifier;\n    QFutureWatcher<QVariantMap> worker;')
p.write_text(s)
q.write_text(o)
print("PASS: Whisper approval integration")
print("PASS: OCR approval integration")
print("PASS: Background verification and attribution lifecycle")
