// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QVariantMap>
#include <QRegularExpression>
#include <QUrl>
#include "voiceallowlist.generated.h"

namespace VoiceApproval {
inline QJsonArray approvals() {
    static const QJsonArray rows = QJsonDocument::fromJson(
        QByteArray::fromBase64(QByteArray(acrossVoiceAllowlistBase64))).array();
    return rows;
}
inline bool validDownload(const QVariantMap &v) {
    const QUrl url(v.value("url").toString());
    const qint64 size = v.value("size").toLongLong();
    return QRegularExpression("^[A-Za-z0-9_-]{1,160}$").match(v.value("id").toString()).hasMatch()
        && QRegularExpression("^[0-9a-f]{64}$").match(v.value("sha256").toString()).hasMatch()
        && size > 0 && size <= 536870912
        && url.isValid() && url.scheme()=="https" && !url.host().isEmpty()
        && url.userInfo().isEmpty() && !url.hasFragment();
}
inline bool matches(const QVariantMap &v, const QJsonArray &rows) {
    if(!validDownload(v)) return false;
    const QJsonObject candidate = QJsonObject::fromVariantMap(v);
    for(const auto &value : rows) {
        const QJsonObject row = value.toObject();
        bool same = true;
        for(const auto &key : QStringList{"id","engine","sha256","size","url","license",
              "creator","attribution","source_revision","model_sha256","config_sha256"}) {
            if(!row.contains(key) || row.value(key).isNull() || row.value(key)!=candidate.value(key)) {
                same = false;
                break;
            }
        }
        if(same && row.value("engine").toString()=="piper-vits") return true;
    }
    return false;
}
inline bool permitted(const QVariantMap &v) {
#ifdef ACROSS_INTERNAL_DEVELOPMENT
    return validDownload(v);
#else
    return matches(v, approvals());
#endif
}
}
