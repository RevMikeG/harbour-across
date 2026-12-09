// SPDX-License-Identifier: MPL-2.0

#include <QCoreApplication>
#include <QDebug>
#include "modelinstall.h"

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    app.setOrganizationName("AcrossTesting");
    app.setApplicationName("ModelInstaller");

    if (argc != 4) {
        qCritical() << "Usage: model-install-test ARCHIVE FROM TO";
        return 2;
    }

    const QString from = QString::fromUtf8(argv[2]);
    const QString to = QString::fromUtf8(argv[3]);

    const QString error = installArchive(
        QString::fromUtf8(argv[1]), from, to
    );

    if (!error.isEmpty()) {
        qCritical().noquote() << error;
        return 1;
    }

    qInfo().noquote()
        << modelRoot() + "/" + from + "_" + to;

    return 0;
}
