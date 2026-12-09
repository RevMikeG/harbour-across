// SPDX-License-Identifier: MPL-2.0
// Automatically generated. Do not edit.

#pragma once

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>

namespace TranslationApproval {

inline const QJsonArray &approvedModels()
{
    static const QJsonArray models =
        QJsonDocument::fromJson(
            QByteArray::fromBase64(
        "W10="
            )
        ).array();

    return models;
}

}
