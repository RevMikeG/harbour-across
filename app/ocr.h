// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once
#include "languagenames.h"
#include "recognitionapproval.h"
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QImageReader>
#include <QImage>
#include <QTransform>
#include <QCryptographicHash>
#include <QFile>
#include <QHash>
#include <memory>
#include <QLibrary>
#include <QSaveFile>
#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <QVariantMap>
#include <QVariantList>
#include <QTimer>
#include <QSettings>
#include <algorithm>

class Ocr : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString text READ text NOTIFY changed)
    Q_PROPERTY(double progress READ progress NOTIFY changed)
    Q_PROPERTY(int revision READ revision NOTIFY changed)
public:
    explicit Ocr(QObject *parent=nullptr):QObject(parent){
        discardCapture();
        connect(&verifier,&QFutureWatcher<QString>::finished,this,[this]{
            active=false;fraction=0;
            const auto error=verifier.result();
            message=error.isEmpty()?tr("Installed recognition model verified"):error;
            ++generation;emit changed();
        });
        connect(&worker,&QFutureWatcher<QVariantMap>::finished,this,[this]{
            auto value=worker.result();active=false;fraction=0;
            if(cleanupPending){cleanupPending=false;discardCapture();}
            result=value.value("text").toString();
            message=value.value("error").toString();
            if(message.isEmpty())message=result.isEmpty()?tr("No text recognised"):tr("Review recognised text before translating");
            emit changed();
        });
    }
    ~Ocr(){verifier.waitForFinished();worker.waitForFinished();active=false;discardCapture();}
    bool busy()const{return active;}
    QString status()const{return message;}
    QString text()const{return result;}
    double progress()const{return fraction;}
    int revision()const{return generation;}
    QString root()const{return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/tessdata";}
    Q_INVOKABLE QVariantList languages()const{
        QVariantList out;
        const QStringList rows={
            "afr|af|Afrikaans","ara|ar|Arabic","ben|bn|Bengali","bul|bg|Bulgarian","cat|ca|Catalan","ces|cs|Czech","chi_sim|zh|Chinese (simplified)","chi_tra|zh|Chinese (traditional)","cym|cy|Welsh","dan|da|Danish","deu|de|German","ell|el|Greek","eng|en|English","est|et|Estonian","fas|fa|Persian","fin|fi|Finnish","fra|fr|French","gle|ga|Irish","heb|he|Hebrew","hin|hi|Hindi","hrv|hr|Croatian","hun|hu|Hungarian","ind|id|Indonesian","isl|is|Icelandic","ita|it|Italian","jpn|ja|Japanese","kor|ko|Korean","lat|la|Latin","lav|lv|Latvian","lit|lt|Lithuanian","msa|ms|Malay","nld|nl|Dutch","nor|no|Norwegian","pol|pl|Polish","por|pt|Portuguese","ron|ro|Romanian","rus|ru|Russian","slk|sk|Slovak","slv|sl|Slovenian","spa|es|Spanish","srp|sr|Serbian","swe|sv|Swedish","tam|ta|Tamil","tel|te|Telugu","tha|th|Thai","tur|tr|Turkish","ukr|uk|Ukrainian","urd|ur|Urdu","vie|vi|Vietnamese"};
        for(const auto &row:rows){auto p=row.split('|');out.append(QVariantMap{{"code",p[0]},{"translationCode",p[1]},{"name",p[0]=="chi_sim"?LanguageNames::display("zh-hans"):p[0]=="chi_tra"?LanguageNames::display("zh-hant"):LanguageNames::display(p[1],p[2])}});}
        std::sort(out.begin(),out.end(),[](const QVariant &a,const QVariant &b){return QString::localeAwareCompare(a.toMap().value("name").toString(),b.toMap().value("name").toString())<0;});
        return out;
    }
    Q_INVOKABLE QVariantList filteredLanguages(QString query)const{
        QVariantList out;
        query=query.trimmed();
        for(const auto &v:languages()){
            auto m=v.toMap();
            if(query.isEmpty()||m.value("name").toString().contains(query,Qt::CaseInsensitive)||m.value("code").toString().contains(query,Qt::CaseInsensitive))out.append(v);
        }
        return out;
    }
    Q_INVOKABLE QVariantList installedLanguages()const{QVariantList out;for(const auto &v:languages())if(installed(v.toMap().value("code").toString()))out.append(v);return out;}
    Q_INVOKABLE bool installed(QString code)const{return valid(code)&&QFileInfo(root()+"/"+code+".traineddata").size()>0;}
    Q_INVOKABLE QString preferred(QString translationCode)const{
        for(const auto &v:installedLanguages()){auto m=v.toMap();if(m.value("translationCode").toString()==translationCode)return m.value("code").toString();}
        if(installed("eng"))return QString("eng");
        const auto available=installedLanguages();
        return available.isEmpty()?QString():available.first().toMap().value("code").toString();
    }
    Q_INVOKABLE QString localUrl(QString path)const{return path.startsWith("file:")?path:QUrl::fromLocalFile(path).toString();}
    Q_INVOKABLE QString picturesDirectory()const{return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);}
    Q_INVOKABLE QString capturePath()const{
        QString dir=QStandardPaths::writableLocation(QStandardPaths::CacheLocation)+"/ocr";
        if(!QDir().mkpath(dir))return {};
        return dir+"/capture.jpg";
    }
    Q_INVOKABLE void discardCapture(){if(worker.isRunning()){cleanupPending=true;return;}QFile::remove(capturePath());}
    Q_INVOKABLE QVariantList imageFiles(QString path)const{
        QVariantList out;
        QString rootPath=QFileInfo(picturesDirectory()).canonicalFilePath();
        QString actual=QFileInfo(path).canonicalFilePath();
        if(rootPath.isEmpty()||actual.isEmpty()||(actual!=rootPath&&!actual.startsWith(rootPath+"/")))return out;
        QDir d(actual);
        for(const auto &info:d.entryInfoList(QDir::Dirs|QDir::NoDotAndDotDot|QDir::NoSymLinks,QDir::Name|QDir::IgnoreCase))
            out.append(QVariantMap{{"name",info.fileName()},{"path",info.absoluteFilePath()},{"folder",true}});
        for(const auto &info:d.entryInfoList(QStringList{"*.jpg","*.jpeg","*.png","*.bmp","*.webp"},QDir::Files|QDir::NoSymLinks,QDir::Time))
            out.append(QVariantMap{{"name",info.fileName()},{"path",info.absoluteFilePath()},{"folder",false}});
        return out;
    }
    Q_INVOKABLE void clear(){if(!active){result.clear();message.clear();emit changed();}}
    Q_INVOKABLE QVariantMap modelInformation(QString code)const{
        return RecognitionApproval::information("tesseract",code,root()+"/"+code+".traineddata",installed(code));
    }
    Q_INVOKABLE void verifyModel(QString code){
        if(active||!installed(code))return;
        const auto m=RecognitionApproval::find("tesseract",code);
        const QString target=root()+"/"+code+".traineddata";
        active=true;fraction=0;message=tr("Verifying installed recognition model");emit changed();
        verifier.setFuture(QtConcurrent::run([target,m]{return RecognitionApproval::verify(target,m);}));
    }
    Q_INVOKABLE void remove(QString code){
        if(active||!valid(code))return;
        if(QFile::remove(root()+"/"+code+".traineddata")){QFile::remove(RecognitionApproval::recordPath(root()+"/"+code+".traineddata"));++generation;message=tr("Recognition language removed");}
        else message=tr("Could not remove recognition language");
        emit changed();
    }
    Q_INVOKABLE void download(QString code){
        if(active||!valid(code)||installed(code))return;
        const auto approval=RecognitionApproval::find("tesseract",code);
        const QByteArray expected=approval.value("sha256").toString().toLatin1();
        const qint64 expectedSize=qint64(approval.value("size").toDouble());
        if(approval.isEmpty()||expectedSize<=1024||expectedSize>32*1024*1024){
            message=tr("Recognition model identity not approved");emit changed();return;
        }
        if(expected.size()!=64){message=tr("Recognition model checksum unavailable");emit changed();return;}
        if(!QDir().mkpath(root())){message=tr("Cannot create recognition storage");emit changed();return;}
        active=true;fraction=0;message=tr("Downloading recognition language");emit changed();
        // Official tagged upstream model, no user text or images sent.
        QNetworkRequest req{QUrl(approval.value("url").toString())};
        auto reply=network.get(req);
        reply->setReadBufferSize(1024*1024);
        auto file=new QSaveFile(root()+"/"+code+".traineddata",this);
        file->setDirectWriteFallback(false);
        if(!file->open(QIODevice::WriteOnly)){reply->abort();reply->deleteLater();file->deleteLater();active=false;message=tr("Cannot save recognition language");emit changed();return;}
        auto count=new qint64(0);
        auto failed=new bool(false);
        auto hash=std::make_shared<QCryptographicHash>(QCryptographicHash::Sha256);
        connect(reply,&QNetworkReply::readyRead,this,[reply,file,count,failed,hash,expectedSize]{
            auto data=reply->readAll();*count+=data.size();hash->addData(data);
            if(*count>expectedSize||file->write(data)!=data.size()){*failed=true;reply->abort();}
        });
        connect(reply,&QNetworkReply::downloadProgress,this,[this](qint64 n,qint64 total){fraction=total>0?qBound(0.0,double(n)/total,1.0):0;emit changed();});
        QTimer::singleShot(300000,reply,[reply]{if(reply->isRunning())reply->abort();});
        connect(reply,&QNetworkReply::finished,this,[this,reply,file,count,failed,hash,expected,expectedSize,approval,code]{
            auto tail=reply->readAll();*count+=tail.size();hash->addData(tail);
            const bool verified=*count==expectedSize&&hash->result().toHex()==expected;
            bool ok=verified&&!*failed&&*count>1024&&*count<=32*1024*1024&&reply->error()==QNetworkReply::NoError&&reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()==200&&file->write(tail)==tail.size();
            if(ok)ok=file->commit();else file->cancelWriting();
            const bool recorded=ok&&RecognitionApproval::writeRecord(root()+"/"+code+".traineddata",approval,false);
            delete count;delete failed;file->deleteLater();reply->deleteLater();
            active=false;fraction=0;
            if(ok){++generation;message=recorded?tr("Recognition language installed"):tr("Recognition language installed; attribution could not be saved");}else message=replyErrorMessage(verified);
            emit changed();
        });
    }
    Q_INVOKABLE void recognise(QString path,QString code,int rotation,double left,double top,double right,double bottom,bool enhance){
        if(active||!installed(code))return;
        if(path.startsWith("file:"))path=QUrl(path).toLocalFile();
        active=true;fraction=0;result.clear();message=tr("Recognising text on device");emit changed();
        const QString directory=root();
        worker.setFuture(QtConcurrent::run([path,code,directory,rotation,left,top,right,bottom,enhance]()->QVariantMap{
            QImageReader reader(path);reader.setAutoTransform(true);
            QSize size=reader.size();
            if(!size.isValid()||size.width()>20000||size.height()>20000||qint64(size.width())*size.height()>80000000)return {{"error",QString("Unsupported image dimensions")}};
            if(size.width()>3000||size.height()>3000){size.scale(3000,3000,Qt::KeepAspectRatio);reader.setScaledSize(size);}
            QImage image=reader.read();
            if(image.isNull())return {{"error",reader.errorString()}};
            if(rotation%90!=0)return {{"error",QString("Invalid image rotation")}};
            if(rotation)image=image.transformed(QTransform().rotate(rotation));
            int x=qBound(0,int(left*image.width()),image.width()-1);
            int y=qBound(0,int(top*image.height()),image.height()-1);
            int x2=qBound(x+1,int(right*image.width()),image.width());
            int y2=qBound(y+1,int(bottom*image.height()),image.height());
            if(x2-x<20||y2-y<20)return {{"error",QString("Select a larger text region")}};
            image=image.copy(x,y,x2-x,y2-y);
            // Indexed grayscale with one byte per pixel, independent of Qt Grayscale8 support.
            QImage gray(image.size(),QImage::Format_Indexed8);
            if(gray.isNull())return {{"error",QString("Cannot allocate grayscale image")}};
            image=image.convertToFormat(QImage::Format_RGB32);
            if(image.isNull())return {{"error",QString("Cannot convert image")}};
            for(int y=0;y<image.height();++y){const QRgb *src=reinterpret_cast<const QRgb*>(image.constScanLine(y));uchar *dst=gray.scanLine(y);for(int x=0;x<image.width();++x)dst[x]=qGray(src[x]);}
            if(enhance){
                int histogram[256]={};
                for(int y=0;y<gray.height();++y){const uchar *p=gray.constScanLine(y);for(int x=0;x<gray.width();++x)++histogram[p[x]];}
                const int trim=gray.width()*gray.height()/100;
                int lo=0,hi=255,n=0;
                while(lo<255&&n+histogram[lo]<=trim)n+=histogram[lo++];
                n=0;while(hi>0&&n+histogram[hi]<=trim)n+=histogram[hi--];
                if(hi-lo>10)for(int y=0;y<gray.height();++y){uchar *p=gray.scanLine(y);for(int x=0;x<gray.width();++x)p[x]=qBound(0,(int(p[x])-lo)*255/(hi-lo),255);}
            }
            QLibrary lib("/usr/share/harbour-across/lib/libacross-ocr.so");lib.setLoadHints(QLibrary::PreventUnloadHint);
            typedef int (*Fn)(const char*,const char*,const unsigned char*,int,int,int,const char**,const char**);
            auto run=reinterpret_cast<Fn>(lib.resolve("lingua_ocr_recognise"));
            if(!run)return {{"error",lib.errorString()}};
            const char *out=nullptr,*err=nullptr;
            int rc=run(directory.toUtf8().constData(),code.toLatin1().constData(),gray.constBits(),gray.width(),gray.height(),gray.bytesPerLine(),&out,&err);
            if(rc)return {{"error",QString::fromUtf8(err?err:"OCR failed")}};
            return {{"text",QString::fromUtf8(out?out:"").trimmed()}};
        }));
    }
signals:
    void changed();
private:
    bool cleanupPending=false;
    QString replyErrorMessage(bool verified)const{return verified?tr("Recognition language download failed"):tr("Download failed or model checksum did not match");}
    bool valid(const QString &code)const{for(const auto &v:languages())if(v.toMap().value("code").toString()==code)return true;return false;}
    QNetworkAccessManager network;
    QFutureWatcher<QString> verifier;
    QFutureWatcher<QVariantMap> worker;
    bool active=false;
    int generation=0;
    double fraction=0;
    QString message,result;
};
