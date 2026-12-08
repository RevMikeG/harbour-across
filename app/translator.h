// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once
#include <QObject>
#include <QFileInfo>
#include <QStandardPaths>
#include <QDir>
#include <QThread>
#include <QString>
#include <QSettings>
#include <QTextBoundaryFinder>
#include <atomic>
#include "engine.h"
#include "universal.h"

class TranslationWorker : public QObject {
    Q_OBJECT
public:
    std::atomic<bool> stop{false};
public slots:
    void run(QString config, QString input, QString from, QString to, bool universal) {
        try {
            if(universal)linguaResetEngine();else linguaCt2Reset();
            if(!universal){
                auto text=linguaTranslate(config.toStdString(),input.toUtf8().toStdString());
                emit completed(QString::fromUtf8(text.data(),int(text.size())).trimmed(),QString());return;
            }
            QString output;
            const QStringList lines=input.split('\n');
            int consumed=0;
            for(int line=0;line<lines.size();++line){
                if(stop.load()){emit completed(QString(),QString());return;}
                if(line>0)output+='\n';
                QString part=lines.at(line);
                if(!part.trimmed().isEmpty()){
                    QTextBoundaryFinder finder(QTextBoundaryFinder::Sentence,part);
                    finder.toStart();int start=0,end;
                    while((end=finder.toNextBoundary())>=0){
                        if(end<=start)continue;
                        QString segment=part.mid(start,end-start);start=end;
                        if(segment.trimmed().isEmpty()){output+=segment;continue;}
                        if(stop.load()){emit completed(QString(),QString());return;}
                        auto text=linguaCt2Translate(config.toStdString(),from.toStdString(),to.toStdString(),segment.toUtf8().toStdString());
                        if(!output.isEmpty()&&!output.at(output.size()-1).isSpace())output+=' ';
                        output+=QString::fromUtf8(text.data(),int(text.size())).trimmed();
                        emit advanced(qMin(0.99,double(consumed+end)/input.size()));
                    }
                }
                consumed+=part.size()+1;
                emit advanced(qMin(0.99,double(consumed)/input.size()));
            }
            emit completed(output.trimmed(),QString());
        } catch(const std::exception &e) {
            emit completed(QString(),QString::fromUtf8(e.what()));
        } catch(...) { emit completed(QString(),QStringLiteral("Offline translation failed")); }
    }
    void reset(){ linguaResetEngine(); linguaCt2Reset(); }
signals:
    void completed(QString result, QString error);
    void advanced(double progress);
};

class Translator : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString result READ result NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString resultEngine READ resultEngine NOTIFY changed)
    Q_PROPERTY(double progress READ progress NOTIFY changed)
    Q_PROPERTY(bool preferUniversal READ preferUniversal WRITE setPreferUniversal NOTIFY changed)
public:
    explicit Translator(QObject *parent=nullptr): QObject(parent), worker(new TranslationWorker) {
        worker->moveToThread(&thread);
        connect(&thread,&QThread::finished,worker,&QObject::deleteLater);
        connect(this,&Translator::requested,worker,&TranslationWorker::run,Qt::QueuedConnection);
        connect(worker,&TranslationWorker::completed,this,[this](QString text,QString error){
            active=false;fraction=0;
            if(!cancelled){output=text; failure=error;if(error.isEmpty()&&!text.isEmpty()){lastEngine=pendingEngine;emit translated(pendingText,text,pendingFrom,pendingTo,pendingEngine);}}else failure.clear();
            emit changed();
        });
        connect(worker,&TranslationWorker::advanced,this,[this](double value){if(active&&!cancelled){fraction=value;emit changed();}});
        thread.start();
    }
    ~Translator(){
        QMetaObject::invokeMethod(worker,"reset",Qt::BlockingQueuedConnection);
        thread.quit(); thread.wait();
    }
    bool busy() const{return active;}
    double progress()const{return fraction;}
    bool preferUniversal()const{return QSettings("uk.thegreens","Across").value("engine/preferUniversal",false).toBool();}
    void setPreferUniversal(bool value){if(active||preferUniversal()==value)return;QSettings("uk.thegreens","Across").setValue("engine/preferUniversal",value);clear();emit changed();}
    QString result() const{return output;}
    QString resultEngine()const{return lastEngine;}
    Q_INVOKABLE void restore(QString text,QString engine){if(!active){output=text;lastEngine=engine;failure.clear();emit changed();}}
    QString error() const{return failure;}
    QString config(const QString &from,const QString &to) const {
        const QString base=QDir::homePath()+"/.local/share/harbour-across/models/";
        const QString alternate=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/models/";
        const QString file="config.intgemm8bitalpha.yml.bergamot.yml";
        for(const QString &dir : {base,alternate}) {
            for(const QString &suffix : {QString(),QStringLiteral(".student.tiny11")}) {
                const QString modern=dir+from+"_"+to+"/"+file;
                if(QFileInfo(modern).isReadable())return modern;
                const QString path=dir+from+to+suffix+"/"+file;
                if(QFileInfo(path).isReadable())return path;
            }
        }
        return QString();
    }
    Q_INVOKABLE QString engineFor(const QString &from,const QString &to) const {
        if(!validCode(from)||!validCode(to)||from==to)return {};
        const auto codes=universalCodes();
        const bool universal=codes.contains(from)&&codes.contains(to);
        if(preferUniversal()&&universal)return "M2M-100";
        if(!config(from,to).isEmpty())return "Bergamot";
        if(universal)return "M2M-100";
        return {};
    }
    Q_INVOKABLE bool available(const QString &from,const QString &to) const {return !engineFor(from,to).isEmpty();}
    Q_INVOKABLE void translate(const QString &text,const QString &from,const QString &to){
        if(active)return;
        output.clear();failure.clear();lastEngine.clear();
        const QString engine=engineFor(from,to);
        const bool universal=engine=="M2M-100";
        const QString cfg=universal?universalRoot():config(from,to);
        if(engine.isEmpty()){failure="Offline model not installed for this direction";emit changed();return;}
        if(text.trimmed().isEmpty()){emit changed();return;}
        if(text.size()>10000){failure="Please use fewer than 10,000 characters";emit changed();return;}
        pendingText=text;pendingFrom=from;pendingTo=to;pendingEngine=engine;
        cancelled=false;worker->stop.store(false);fraction=0;active=true;emit changed();
        emit requested(cfg,text,from,to,universal);
    }
    Q_INVOKABLE void unload(){if(!active)QMetaObject::invokeMethod(worker,"reset",Qt::BlockingQueuedConnection);}
    Q_INVOKABLE void clear(){if(!active){output.clear();failure.clear();lastEngine.clear();emit changed();}}
    Q_INVOKABLE void cancel(){if(active){cancelled=true;worker->stop.store(true);failure="Cancelling: waiting for the current translation to finish";emit changed();}}
signals:
    void changed();
    void requested(QString config,QString input,QString from,QString to,bool universal);
    void translated(QString source,QString target,QString from,QString to,QString engine);
private:
    QThread thread;
    TranslationWorker *worker;
    bool active=false,cancelled=false;
    double fraction=0;
    QString output,failure,lastEngine,pendingText,pendingFrom,pendingTo,pendingEngine;
};
