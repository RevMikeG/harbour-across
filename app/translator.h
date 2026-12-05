#pragma once
#include <QObject>
#include <QFileInfo>
#include <QStandardPaths>
#include <QDir>
#include <QThread>
#include <QString>
#include "engine.h"
#include "universal.h"

class TranslationWorker : public QObject {
    Q_OBJECT
public slots:
    void run(QString config, QString input, QString from, QString to, bool universal) {
        try {
            if(universal)linguaResetEngine();else linguaCt2Reset();
            auto text=universal?linguaCt2Translate(config.toStdString(),from.toStdString(),to.toStdString(),input.toUtf8().toStdString()):linguaTranslate(config.toStdString(), input.toUtf8().toStdString());
            emit completed(QString::fromUtf8(text.data(),int(text.size())).trimmed(),QString());
        } catch(const std::exception &e) {
            emit completed(QString(),QString::fromUtf8(e.what()));
        } catch(...) { emit completed(QString(),QStringLiteral("Offline translation failed")); }
    }
    void reset(){ linguaResetEngine(); linguaCt2Reset(); }
signals:
    void completed(QString result, QString error);
};

class Translator : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString result READ result NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
public:
    explicit Translator(QObject *parent=nullptr): QObject(parent), worker(new TranslationWorker) {
        worker->moveToThread(&thread);
        connect(&thread,&QThread::finished,worker,&QObject::deleteLater);
        connect(this,&Translator::requested,worker,&TranslationWorker::run,Qt::QueuedConnection);
        connect(worker,&TranslationWorker::completed,this,[this](QString text,QString error){
            active=false;
            if(!cancelled){output=text; failure=error;}
            emit changed();
        });
        thread.start();
    }
    ~Translator(){
        QMetaObject::invokeMethod(worker,"reset",Qt::BlockingQueuedConnection);
        thread.quit(); thread.wait();
    }
    bool busy() const{return active;}
    QString result() const{return output;}
    QString error() const{return failure;}
    QString config(const QString &from,const QString &to) const {
        const QString base=QDir::homePath()+"/.local/share/harbour-lingua/models/";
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
        if(!config(from,to).isEmpty())return "Bergamot";
        const auto codes=universalCodes();
        if(codes.contains(from)&&codes.contains(to))return "M2M-100";
        return {};
    }
    Q_INVOKABLE bool available(const QString &from,const QString &to) const {return !engineFor(from,to).isEmpty();}
    Q_INVOKABLE void translate(const QString &text,const QString &from,const QString &to){
        if(active)return;
        output.clear();failure.clear();
        const QString engine=engineFor(from,to);
        const bool universal=engine=="M2M-100";
        const QString cfg=universal?universalRoot():config(from,to);
        if(engine.isEmpty()){failure="Offline model not installed for this direction";emit changed();return;}
        if(text.trimmed().isEmpty()){emit changed();return;}
        if(text.size()>10000){failure="Please use fewer than 10,000 characters";emit changed();return;}
        cancelled=false;active=true;emit changed();
        emit requested(cfg,text,from,to,universal);
    }
    Q_INVOKABLE void unload(){if(!active)QMetaObject::invokeMethod(worker,"reset",Qt::BlockingQueuedConnection);}
    Q_INVOKABLE void clear(){if(!active){output.clear();failure.clear();emit changed();}}
    Q_INVOKABLE void cancel(){if(active){cancelled=true;failure="Cancelling: waiting for the current translation to finish";emit changed();}}
signals:
    void changed();
    void requested(QString config,QString input,QString from,QString to,bool universal);
private:
    QThread thread;
    TranslationWorker *worker;
    bool active=false,cancelled=false;
    QString output,failure;
};
