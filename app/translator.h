#pragma once
#include <QObject>
#include <QProcess>
#include <QFileInfo>
#include <QDir>
#include <QStandardPaths>
#include <QTimer>
class Translator : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString result READ result NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
public:
    explicit Translator(QObject *parent=nullptr): QObject(parent) {
        timer.setSingleShot(true);
        connect(&timer,&QTimer::timeout,this,[this]{ failure="Translation timed out"; process.kill(); emit changed(); });
        connect(&process,&QProcess::started,this,[this]{ process.write(input); process.closeWriteChannel(); });
        connect(&process,&QProcess::errorOccurred,this,[this](QProcess::ProcessError e){
            if(e==QProcess::FailedToStart) { timer.stop(); failure="Could not start offline engine"; emit changed(); }
        });
        connect(&process,static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),this,[this](int code,QProcess::ExitStatus status){
            timer.stop();
            if(code==0 && status==QProcess::NormalExit && failure.isEmpty()) output=QString::fromUtf8(process.readAllStandardOutput()).trimmed();
            else if(failure.isEmpty()) failure="Translation failed. Check the installed model.";
            emit changed();
        });
    }
    ~Translator(){ if(busy()){process.kill();process.waitForFinished(1000);} }
    bool busy() const {return process.state()!=QProcess::NotRunning;}
    QString result() const{return output;}
    QString error() const{return failure;}
    QString config(const QString &from,const QString &to) const {
        const QString base=QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)+"/harbour-lingua/models/";
        const QString file="config.intgemm8bitalpha.yml.bergamot.yml";
        const QString direct=base+from+to+"/"+file;
        if(QFileInfo::exists(direct))return direct;
        const QString legacy=base+from+to+".student.tiny11/"+file;
        return QFileInfo::exists(legacy)?legacy:QString();
    }
    Q_INVOKABLE bool available(const QString &from,const QString &to) const {
        return from!=to && !config(from,to).isEmpty();
    }
    Q_INVOKABLE void translate(const QString &text,const QString &from,const QString &to){
        if(busy())return;
        output.clear();failure.clear();
        const QString cfg=config(from,to);
        if(cfg.isEmpty()){failure="Offline model not installed for this direction";emit changed();return;}
        if(text.trimmed().isEmpty()){emit changed();return;}
        if(text.size()>10000){failure="Please use fewer than 10,000 characters";emit changed();return;}
        input=text.toUtf8()+"\n";
        process.setWorkingDirectory(QFileInfo(cfg).absolutePath());
        process.setProgram("/usr/bin/harbour-lingua-engine");
        process.setArguments({"--model-config-paths",cfg,"--cpu-threads","2","--log-level","off"});
        process.start();
        timer.start(60000);
        emit changed();
    }
    Q_INVOKABLE void clear(){if(!busy()){output.clear();failure.clear();emit changed();}}
    Q_INVOKABLE void cancel(){if(busy()){failure="Translation cancelled";process.kill();emit changed();}}
signals:
    void changed();
private:
    QProcess process;
    QTimer timer;
    QByteArray input;
    QString output,failure;
};
