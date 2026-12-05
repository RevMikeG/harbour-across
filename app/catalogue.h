#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QVariantList>
#include <QMap>
#include <QRegularExpression>
#include <QCryptographicHash>
#include <QTemporaryFile>
#include <QQueue>
#include <QtConcurrent/QtConcurrentRun>
#include <QFutureWatcher>
#include "modelinstall.h"
class Catalogue: public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList languages READ languages NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(double progress READ progress NOTIFY changed)
    Q_PROPERTY(int revision READ revision NOTIFY changed)
public:
    explicit Catalogue(QObject *parent=nullptr):QObject(parent){}
    QVariantList languages() const{return langs;}
    bool busy()const{return loading;}
    QString status()const{return message;}
    double progress()const{return fraction;}
    int revision()const{return generation;}
    ~Catalogue(){if(watcher.isRunning())watcher.waitForFinished();}
    Q_INVOKABLE void refresh(){
        if(loading)return;
        loading=true;message=tr("Fetching direct language models…");emit changed();
        auto reply=net.get(QNetworkRequest(QUrl("https://translatelocally.com/models.json")));
        connect(reply,&QNetworkReply::finished,this,[this,reply]{
            loading=false;
            if(reply->error()!=QNetworkReply::NoError){message=reply->errorString();reply->deleteLater();emit changed();return;}
            auto doc=QJsonDocument::fromJson(reply->readAll());reply->deleteLater();
            auto array=doc.object().value("models").toArray();
            if(array.isEmpty()){message=tr("No models in catalogue");emit changed();return;}
            entries=array;QMap<QString,QString> names;
            for(auto v:entries){
                auto o=v.toObject();auto tags=o.value("srcTags").toObject();
                for(auto i=tags.begin();i!=tags.end();++i)names[i.key()]=i.value().toString();
                auto target=o.value("trgTag").toString();
                if(!target.isEmpty())names[target]=o.value("trg").toString();
            }
            langs.clear();
            for(auto i=names.begin();i!=names.end();++i)langs.append(QVariantMap{{"code",i.key()},{"name",i.value().isEmpty()?i.key():i.value()}});
            message=tr("Select two languages to check direct model availability");emit catalogueChanged();emit changed();
        });
    }
    Q_INVOKABLE QVariantMap find(QString from,QString to)const{
        if(from==to)return {};
        QJsonObject best;
        for(auto v:entries){
            auto o=v.toObject();
            if(!o.value("srcTags").toObject().contains(from)||o.value("trgTag").toString()!=to)continue;
            if(QUrl(o.value("url").toString()).scheme()!="https" || !QRegularExpression("^[a-fA-F0-9]{64}$").match(o.value("checksum").toString()).hasMatch())continue;
            if(best.isEmpty()||(best.value("type").toString()!="tiny"&&o.value("type").toString()=="tiny"))best=o;
        }
        return best.toVariantMap();
    }
    Q_INVOKABLE bool installed(QString from,QString to) const {
        if(!validCode(from)||!validCode(to))return false;
        const QString cfg="/config.intgemm8bitalpha.yml.bergamot.yml";
        return QFileInfo::exists(modelRoot()+"/"+from+"_"+to+cfg)
            || QFileInfo::exists(modelRoot()+"/"+from+to+cfg)
            || QFileInfo::exists(QDir::homePath()+"/.local/share/harbour-lingua/models/"+from+to+".student.tiny11"+cfg);
    }
    Q_INVOKABLE void downloadPair(QString from,QString to){
        if(loading||from==to||!validCode(from)||!validCode(to))return;
        queue.clear();
        for(int i=0;i<2;++i){
            QString a=i?to:from,b=i?from:to;
            if(installed(a,b))continue;
            auto item=find(a,b);
            if(!item.isEmpty()){item["from"]=a;item["to"]=b;queue.enqueue(item);}
        }
        if(queue.isEmpty()){message=tr("No missing verified direct models available");emit changed();return;}
        loading=true;next();
    }
signals:void changed();
    void catalogueChanged();
private:
    QQueue<QVariantMap> queue;
    QFutureWatcher<QString> watcher;
    double fraction=0;
    int generation=0;
    void fail(const QString &why){queue.clear();loading=false;fraction=0;message=why;emit changed();}
    void next(){
        if(queue.isEmpty()){loading=false;fraction=1;message=tr("Available direct models installed");emit changed();return;}
        auto item=queue.dequeue();
        QString from=item.value("from").toString(),to=item.value("to").toString();
        fraction=0;message=tr("Downloading %1 → %2").arg(from,to);emit changed();
        auto file=new QTemporaryFile(this);
        if(!file->open()){file->deleteLater();fail(tr("Cannot create download file"));return;}
        auto hash=std::make_shared<QCryptographicHash>(QCryptographicHash::Sha256);
        auto bad=std::make_shared<bool>(false);
        QNetworkRequest req{QUrl(item.value("url").toString())};
        req.setAttribute(QNetworkRequest::FollowRedirectsAttribute,true);
        auto reply=net.get(req);
        connect(reply,&QNetworkReply::readyRead,this,[file,hash,bad,reply]{
            QByteArray data=reply->readAll();
            if(file->size()+data.size()>536870912||file->write(data)!=data.size()){*bad=true;reply->abort();return;}
            hash->addData(data);
        });
        connect(reply,&QNetworkReply::downloadProgress,this,[this](qint64 done,qint64 total){fraction=total>0?double(done)/total:0;emit changed();});
        connect(reply,&QNetworkReply::finished,this,[this,file,hash,bad,reply,item,from,to]{
            QByteArray tail=reply->readAll();
            if(file->size()+tail.size()>536870912||file->write(tail)!=tail.size())*bad=true;
            hash->addData(tail);
            bool ok=!*bad&&reply->error()==QNetworkReply::NoError&&reply->url().scheme()=="https"&&hash->result().toHex()==item.value("checksum").toByteArray().toLower();
            reply->deleteLater();
            file->close();
            if(!ok){file->deleteLater();fail(tr("Download failed or checksum mismatch"));return;}
            message=tr("Installing %1 → %2").arg(from,to);emit changed();
            connect(&watcher,&QFutureWatcher<QString>::finished,this,[this,file]{
                QString error=watcher.result();
                watcher.disconnect(this);file->deleteLater();
                if(!error.isEmpty()){fail(error);return;}
                ++generation;emit changed();next();
            });
            QString path=file->fileName();
            watcher.setFuture(QtConcurrent::run([path,from,to]{return installArchive(path,from,to);}));
        });
    }
    QNetworkAccessManager net;
    QJsonArray entries;
    QVariantList langs;
    bool loading=false;
    QString message=tr("Refresh catalogue to discover direct language models");
};
