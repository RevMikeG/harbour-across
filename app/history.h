// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QSaveFile>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QStandardPaths>
#include <QSettings>
#include <QDateTime>
#include <QUuid>

class TranslationHistory : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
public:
    explicit TranslationHistory(QObject *parent=nullptr):QObject(parent){
        QFile file(path());
        if(!file.exists())return;
        if(!file.open(QIODevice::ReadOnly)||file.size()>32*1024*1024){failure=tr("Cannot read translation history");return;}
        QJsonParseError parse;
        auto doc=QJsonDocument::fromJson(file.readAll(),&parse);
        if(parse.error!=QJsonParseError::NoError||!doc.isArray()){failure=tr("Invalid history file");return;}
        for(auto v:doc.array()){
            auto o=v.toObject();
            if(!o.value("id").toString().isEmpty()&&!o.value("source").toString().isEmpty()&&!o.value("target").toString().isEmpty())items.append(o);
        }
    }
    bool enabled()const{return QSettings("uk.thegreens","Across").value("history/enabled",false).toBool();}
    void setEnabled(bool value){QSettings s("uk.thegreens","Across");s.setValue("history/enabled",value);s.sync();emit changed();}
    int revision()const{return generation;}
    QString error()const{return failure;}
    Q_INVOKABLE QVariantList entries(QString query=QString(),bool favouritesOnly=false)const{
        QVariantList result;
        for(const auto &o:items){
            if(favouritesOnly&&!o.value("favourite").toBool())continue;
            if(!query.isEmpty()&&!o.value("source").toString().contains(query,Qt::CaseInsensitive)&&!o.value("target").toString().contains(query,Qt::CaseInsensitive)&&!o.value("from").toString().contains(query,Qt::CaseInsensitive)&&!o.value("to").toString().contains(query,Qt::CaseInsensitive))continue;
            result.append(o.toVariantMap());
        }
        return result;
    }
    Q_INVOKABLE bool isFavourite(QString source,QString target,QString from,QString to)const{
        int i=find(source,target,from,to);
        return i>=0&&items.at(i).value("favourite").toBool();
    }
    Q_INVOKABLE void toggleCurrent(QString source,QString target,QString from,QString to,QString engine){
        if(source.trimmed().isEmpty()||target.trimmed().isEmpty()||source.size()>10000||target.size()>40000)return;
        int i=find(source,target,from,to);
        auto next=items;
        if(i>=0){
            auto o=next.at(i);
            bool fav=!o.value("favourite").toBool();
            if(!fav&&!enabled())next.removeAt(i);
            else{o["favourite"]=fav;next[i]=o;}
        }else next.prepend(makeEntry(source,target,from,to,engine,true));
        trim(next);commit(next);
    }
    void record(QString source,QString target,QString from,QString to,QString engine){
        if(!enabled()||source.trimmed().isEmpty()||target.trimmed().isEmpty()||source.size()>10000||target.size()>40000)return;
        auto next=items;
        int i=find(source,target,from,to);
        auto o=i>=0?next.takeAt(i):makeEntry(source,target,from,to,engine,false);
        o["date"]=QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
        o["engine"]=engine;next.prepend(o);trim(next);commit(next);
    }
    Q_INVOKABLE void toggleFavourite(QString id){
        auto next=items;
        for(int i=0;i<next.size();++i)if(next.at(i).value("id").toString()==id){
            auto o=next.at(i);bool fav=!o.value("favourite").toBool();
            if(!fav&&!enabled())next.removeAt(i);else{o["favourite"]=fav;next[i]=o;}
            trim(next);commit(next);return;
        }
    }
    Q_INVOKABLE void remove(QString id){
        auto next=items;
        for(int i=0;i<next.size();++i)if(next.at(i).value("id").toString()==id){next.removeAt(i);commit(next);return;}
    }
    Q_INVOKABLE void clearHistory(bool includeFavourites){
        QList<QJsonObject> next;
        if(!includeFavourites)for(const auto &o:items)if(o.value("favourite").toBool())next.append(o);
        commit(next);
    }
signals:
    void changed();
private:
    QList<QJsonObject> items;
    int generation=0;
    QString failure;
    QString path()const{return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/translation-history.json";}
    int find(const QString &source,const QString &target,const QString &from,const QString &to)const{
        for(int i=0;i<items.size();++i){const auto o=items.at(i);
            if(o.value("source").toString()==source&&o.value("target").toString()==target&&o.value("from").toString()==from&&o.value("to").toString()==to)return i;
        }return -1;
    }
    QJsonObject makeEntry(QString source,QString target,QString from,QString to,QString engine,bool fav)const{
        return QJsonObject{{"id",QUuid::createUuid().toString()},{"source",source},{"target",target},{"from",from},{"to",to},{"engine",engine},{"date",QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},{"favourite",fav}};
    }
    void trim(QList<QJsonObject> &next)const{
        int ordinary=0;
        for(int i=0;i<next.size();){
            if(!next.at(i).value("favourite").toBool()&&++ordinary>200)next.removeAt(i);
            else ++i;
        }
    }
    void commit(const QList<QJsonObject> &next){
        QJsonArray a;for(const auto &o:next)a.append(o);
        QByteArray data=QJsonDocument(a).toJson(QJsonDocument::Compact);
        if(data.size()>32*1024*1024){failure=tr("History storage limit reached; remove some entries");emit changed();return;}
        if(!QDir().mkpath(QFileInfo(path()).absolutePath())){failure=tr("Cannot create history storage");emit changed();return;}
        QSaveFile file(path());
        if(!file.open(QIODevice::WriteOnly)||!file.setPermissions(QFileDevice::ReadOwner|QFileDevice::WriteOwner)||file.write(data)!=data.size()||!file.commit()){
            failure=tr("Cannot save translation history");emit changed();return;
        }
        items=next;failure.clear();++generation;emit changed();
    }
};
