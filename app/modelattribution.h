// SPDX-License-Identifier: MPL-2.0

#pragma once

#include <QJsonObject>
#include <QJsonDocument>
#include <QDateTime>
#include <QSaveFile>
#include <QFile>
#include <QFileInfo>
#include <QDir>

#include "translationapproval.h"
#include "translationallowlist.generated.h"

namespace ModelAttribution {

inline QJsonObject create(
    const QJsonObject &entry,
    const QString &from,
    const QString &to)
{
    const auto identity =
        TranslationApproval::identity(entry,from,to);

    if(identity.isEmpty())
        return {};

    const auto approval =
        TranslationApproval::approvalDetails(
            entry,from,to,
            TranslationApproval::approvedModels()
        );

    QJsonObject record{
        {"schema",1},
        {"identity",identity},
        {"source",from},
        {"target",to},
        {"provider",entry.value("linguaRepository")},
        {"model",entry.value("shortName")},
        {"approved_at_installation",!approval.isEmpty()},
        {"installed_at",
            QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
        {"configuration_generated_by_across",true}
    };

    if(!approval.isEmpty()){
        record["approval_id"]=approval.value("id");
        record["license"]=approval.value("license");
        record["license_url"]=approval.value("license_url");
        record["attribution"]=approval.value("attribution");
    }

    return record;
}

inline bool write(
    const QString &directory,
    const QJsonObject &record)
{
    if(record.isEmpty())
        return false;

    QSaveFile file(
        QDir(directory).filePath("attribution.json")
    );

    file.setDirectWriteFallback(false);

    const QByteArray data=
        QJsonDocument(record).toJson(QJsonDocument::Indented);

    return file.open(QIODevice::WriteOnly)
        && file.write(data)==data.size()
        && file.commit();
}

inline QJsonObject read(
    const QString &directory,
    const QString &from,
    const QString &to)
{
    const QString path=
        QDir(directory).filePath("attribution.json");

    if(QFileInfo(path).isSymLink())
        return {};

    QFile file(path);

    if(!file.open(QIODevice::ReadOnly) ||
       file.size()>256*1024)
        return {};

    QJsonParseError error;
    const auto document=QJsonDocument::fromJson(
        file.readAll(),&error
    );

    if(error.error!=QJsonParseError::NoError ||
       !document.isObject())
        return {};

    const auto record=document.object();

    if(record.value("schema").toInt()!=1 ||
       record.value("source").toString()!=from ||
       record.value("target").toString()!=to)
        return {};

    const auto identity=record.value("identity").toObject();

    if(identity.isEmpty() ||
       identity.value("source").toString()!=from ||
       identity.value("target").toString()!=to)
        return {};

    if(record.value("approved_at_installation").toBool()){
        if(record.value("license").toString().isEmpty() ||
           record.value("attribution").toString().isEmpty())
            return {};
    }

    return record;
}

}
