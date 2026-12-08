// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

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
