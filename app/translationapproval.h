// SPDX-License-Identifier: MPL-2.0

#pragma once

#include <QJsonObject>
#include <QJsonArray>
#include <QStringList>
#include <QRegularExpression>
#include <algorithm>

namespace TranslationApproval {

inline QString provider(QString name)
{
    return name.trimmed().toLower();
}

inline QJsonArray canonicalFiles(const QJsonArray &files)
{
    QList<QJsonObject> sorted;

    for (const auto &value : files) {
        const auto f = value.toObject();

        sorted.append(QJsonObject{
            {"role", f.value("role")},
            {"url", f.value("url")},
            {"hash", f.value("hash").toString().toLower()},
            {"rawHash", f.value("rawHash").toString().toLower()},
            {"size", f.value("size")},
            {"rawSize", f.value("rawSize")}
        });
    }

    std::sort(
        sorted.begin(),
        sorted.end(),
        [](const QJsonObject &a, const QJsonObject &b) {
            return a.value("role").toString()
                 < b.value("role").toString();
        }
    );

    QJsonArray result;

    for (const auto &file : sorted)
        result.append(file);

    return result;
}

inline QJsonObject identity(
    const QJsonObject &entry,
    const QString &source,
    const QString &target)
{
    const QString repo = provider(
        entry.value("linguaRepository").toString()
    );

    if (source.isEmpty() || target.isEmpty() ||
        source == target ||
        !entry.value("srcTags").toObject().contains(source) ||
        entry.value("trgTag").toString() != target)
        return {};

    if (repo == "mozilla") {
        return QJsonObject{
            {"provider", repo},
            {"source", source},
            {"target", target},
            {"version", entry.value("version")},
            {"architecture", entry.value("type")},
            {"files", canonicalFiles(
                entry.value("files").toArray()
            )}
        };
    }

    if (repo != "translatelocally" &&
        repo != "opus-mt" &&
        repo != "hplt")
        return {};

    return QJsonObject{
        {"provider", repo},
        {"source", source},
        {"target", target},
        {"name", entry.value("shortName")},
        {"url", entry.value("url")},
        {"archive_sha256",
            entry.value("checksum").toString().toLower()}
    };
}

inline qint64 approvedArchiveSize(
    const QJsonObject &entry,
    const QString &source,
    const QString &target,
    const QJsonArray &approved)
{
    const auto candidate = identity(
        entry, source, target
    );

    if (candidate.isEmpty() ||
        candidate.value("provider").toString()=="mozilla")
        return -1;

    for (const auto &value : approved) {

        const auto approval = value.toObject();

        if (!approval.value("approved").toBool(false))
            continue;

        if (approval.value("identity").toObject()
            != candidate)
            continue;

        const double size =
            approval.value("archive_size").toDouble(-1);

        if (size <= 0 || size > 536870912)
            return -1;

        const qint64 bytes = qint64(size);

        if (double(bytes) != size)
            return -1;

        return bytes;
    }

    return -1;
}

inline QJsonObject approvalDetails(
    const QJsonObject &entry,
    const QString &source,
    const QString &target,
    const QJsonArray &approved)
{
    const auto candidate = identity(
        entry, source, target
    );

    if (candidate.isEmpty())
        return {};

    for (const auto &value : approved) {

        const auto approval = value.toObject();

        if (!approval.value("approved").toBool(false))
            continue;

        if (approval.value("identity").toObject()
            == candidate)
            return approval;
    }

    return {};
}

inline bool matches(
    const QJsonObject &entry,
    const QString &source,
    const QString &target,
    const QJsonArray &approved)
{
    const auto candidate = identity(
        entry, source, target
    );

    if (candidate.isEmpty())
        return false;

    for (const auto &value : approved) {

        const auto approval = value.toObject();

        if (!approval.value("approved").toBool(false))
            continue;

        if (approval.value("identity").toObject()
            == candidate)
            return true;
    }

    return false;
}

}
