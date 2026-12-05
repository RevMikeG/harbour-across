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
class Catalogue: public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList languages READ languages NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
public:
    explicit Catalogue(QObject *parent=nullptr):QObject(parent){}
    QVariantList languages() const{return langs;}
    bool busy()const{return loading;}
    QString status()const{return message;}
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
            message=tr("Select two languages to check direct model availability");emit changed();
        });
    }
    Q_INVOKABLE QVariantMap find(QString from,QString to)const{
        if(from==to)return {};
        QJsonObject best;
        for(auto v:entries){
            auto o=v.toObject();
            if(!o.value("srcTags").toObject().contains(from)||o.value("trgTag").toString()!=to)continue;
            if(QUrl(o.value("url").toString()).scheme()!="https")continue;
            if(best.isEmpty()||(best.value("type").toString()!="tiny"&&o.value("type").toString()=="tiny"))best=o;
        }
        return best.toVariantMap();
    }
signals:void changed();
private:
    QNetworkAccessManager net;
    QJsonArray entries;
    QVariantList langs;
    bool loading=false;
    QString message=tr("Refresh catalogue to discover direct language models");
};
