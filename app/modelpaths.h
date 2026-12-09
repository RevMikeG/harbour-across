// SPDX-License-Identifier: MPL-2.0

#pragma once

#include <QString>
#include <QStringList>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QRegularExpression>

namespace ModelPaths {

inline QStringList roots()
{
    return {
        QDir::homePath()+"/.local/share/harbour-across/models",
        QStandardPaths::writableLocation(
            QStandardPaths::AppDataLocation
        )+"/models"
    };
}

inline QString configuration(
    const QString &from,const QString &to)
{
    static const QRegularExpression safe(
        "^[a-zA-Z0-9-]{2,16}$"
    );

    if(!safe.match(from).hasMatch() ||
       !safe.match(to).hasMatch() ||
       from==to)
        return {};

    const QStringList names={
        from+"_"+to,
        from+to,
        from+to+".student.tiny11"
    };

    for(const QString &root:roots()){
        for(const QString &name:names){

            const QString path=
                root+"/"+name+
                "/config.intgemm8bitalpha.yml.bergamot.yml";

            const QFileInfo info(path);

            if(info.isFile() && info.isReadable())
                return path;
        }
    }

    return {};
}

}
