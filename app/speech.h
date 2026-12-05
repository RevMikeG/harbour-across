#pragma once
#include <QObject>
#include <QString>
#include <QByteArray>
#include <QFutureWatcher>
#include <QTemporaryDir>
#include <QSoundEffect>
class Speech:public QObject{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString section READ currentSection NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString englishVoice READ englishVoice WRITE setEnglishVoice NOTIFY changed)
public:
    explicit Speech(QObject *parent=nullptr);
    ~Speech() override;
    bool busy()const{return generating||playing;}
    QString currentSection()const{return section;}
    QString status()const{return message;}
    QString englishVoice()const;
    void setEnglishVoice(QString value);
    Q_INVOKABLE bool supported(QString language)const;
    Q_INVOKABLE void say(QString text,QString language,QString part);
    Q_INVOKABLE void stop();
signals:
    void changed();
private:
    void completed();
    void finish();
    QTemporaryDir temp;
    QSoundEffect player;
    QFutureWatcher<QByteArray> worker;
    QString directory,path,section,message;
    bool generating=false,playing=false,started=false,cancelled=false;
    unsigned serial=0;
};
