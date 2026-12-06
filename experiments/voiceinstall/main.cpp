#include <QCoreApplication>
#include <QDebug>
#include "voiceinstall.h"

int main(int argc,char **argv)
{
    QCoreApplication app(argc,argv);

    if(argc!=4) {
        qCritical() << "Usage: voiceinstall archive destination id";
        return 1;
    }

    const QString error=VoiceInstall::extract(
        QString::fromLocal8Bit(argv[1]),
        QString::fromLocal8Bit(argv[2]),
        QString::fromLocal8Bit(argv[3])
    );

    if(!error.isEmpty()) {
        qCritical() << error;
        return 2;
    }

    qInfo() << "PASS: Voice extracted successfully";

    return 0;
}
