// SPDX-License-Identifier: MPL-2.0

#include "translationapproval.h"
#include "translationallowlist.generated.h"

#include <QCoreApplication>
#include <QDebug>
#include <cstdlib>

static int passed = 0;

static void check(bool condition, const char *name)
{
    if (!condition) {
        qCritical() << "FAIL:" << name;
        std::exit(1);
    }

    qInfo() << "PASS:" << name;
    ++passed;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    using namespace TranslationApproval;

    QJsonObject entry{
        {"linguaRepository", "TranslateLocally"},
        {"srcTags", QJsonObject{{"de", "German"}}},
        {"trgTag", "en"},
        {"shortName", "de-en-tiny"},
        {"url", "https://example.org/model.tar.gz"},
        {"checksum", QString(64, 'a')}
    };

    QJsonObject approval{
        {"approved", true},
        {"identity", identity(entry, "de", "en")}
    };

    QJsonArray registry{approval};

    check(
        matches(entry, "de", "en", registry),
        "Exact archive identity accepted"
    );

    check(
        !matches(entry, "de", "en", QJsonArray{}),
        "Empty registry rejects download"
    );

    check(
        !matches(entry, "en", "de", registry),
        "Reversed language direction rejected"
    );

    check(
        !matches(entry, "fr", "en", registry),
        "Unapproved source language rejected"
    );

    auto changed = entry;
    changed["checksum"] = QString(64, 'b');

    check(
        !matches(changed, "de", "en", registry),
        "Changed checksum rejected"
    );

    changed = entry;
    changed["url"] = "https://example.org/other.tar.gz";

    check(
        !matches(changed, "de", "en", registry),
        "Changed download URL rejected"
    );

    changed = entry;
    changed["linguaRepository"] = "HPLT";

    check(
        !matches(changed, "de", "en", registry),
        "Changed provider rejected"
    );

    changed = entry;
    changed["shortName"] = "de-en-base";

    check(
        !matches(changed, "de", "en", registry),
        "Changed archive name rejected"
    );

    approval["approved"] = false;

    check(
        !matches(entry, "de", "en", QJsonArray{approval}),
        "Explicitly unapproved identity rejected"
    );

    changed = entry;
    changed["approved"] = true;

    check(
        !matches(changed, "de", "en", QJsonArray{}),
        "Remote metadata cannot approve itself"
    );

    QJsonObject file{
        {"role", "model"},
        {"url", "https://example.org/model.zst"},
        {"hash", QString(64, 'c')},
        {"rawHash", QString(64, 'd')},
        {"size", 100},
        {"rawSize", 200}
    };

    QJsonObject mozilla{
        {"linguaRepository", "Mozilla"},
        {"srcTags", QJsonObject{{"en", "English"}}},
        {"trgTag", "sv"},
        {"type", "tiny"},
        {"version", "3.0"},
        {"files", QJsonArray{file}}
    };

    QJsonArray mozillaRegistry{
        QJsonObject{
            {"approved", true},
            {"identity", identity(mozilla, "en", "sv")}
        }
    };

    check(
        matches(mozilla, "en", "sv", mozillaRegistry),
        "Exact Mozilla identity accepted"
    );

    changed = mozilla;
    changed["version"] = "4.0";

    check(
        !matches(changed, "en", "sv", mozillaRegistry),
        "Changed Mozilla version rejected"
    );

    changed = mozilla;
    changed["type"] = "base";

    check(
        !matches(changed, "en", "sv", mozillaRegistry),
        "Changed Mozilla architecture rejected"
    );

    changed = mozilla;
    file["rawHash"] = QString(64, 'e');
    changed["files"] = QJsonArray{file};

    check(
        !matches(changed, "en", "sv", mozillaRegistry),
        "Changed decompressed checksum rejected"
    );

    changed = mozilla;
    changed["files"] = QJsonArray{};

    check(
        !matches(changed, "en", "sv", mozillaRegistry),
        "Missing Mozilla component rejected"
    );

    check(
        approvedModels().size() >= 43,
        "Compiled registry contains reviewed Mozilla models"
    );

    int mozillaCount=0;

    for(const auto &value:approvedModels()){

        const auto approved=value.toObject();
        const auto id=approved.value("identity").toObject();

        if(id.value("provider").toString()!="mozilla")
            continue;

        ++mozillaCount;

        QJsonObject modelEntry{
            {"linguaRepository", "Mozilla"},
            {"srcTags", QJsonObject{
                {id.value("source").toString(), "Source"}
            }},
            {"trgTag", id.value("target")},
            {"type", id.value("architecture")},
            {"version", id.value("version")},
            {"files", id.value("files")}
        };

        check(
            matches(
                modelEntry,
                id.value("source").toString(),
                id.value("target").toString(),
                approvedModels()
            ),
            "Compiled Mozilla identity accepted"
        );

        modelEntry["version"]="99.0";

        check(
            !matches(
                modelEntry,
                id.value("source").toString(),
                id.value("target").toString(),
                approvedModels()
            ),
            "Unapproved Mozilla version rejected"
        );
    }

    check(
        mozillaCount==43,
        "All 43 Mozilla identities compiled"
    );

    QJsonObject sizedApproval{
        {"approved", true},
        {"identity", identity(entry, "de", "en")},
        {"archive_size", 123456}
    };

    check(
        approvedArchiveSize(
            entry, "de", "en",
            QJsonArray{sizedApproval}
        ) == 123456,
        "Exact approved archive size returned"
    );

    check(
        approvedArchiveSize(
            entry, "en", "de",
            QJsonArray{sizedApproval}
        ) == -1,
        "Size lookup rejects reversed direction"
    );

    check(
        approvedArchiveSize(
            entry, "de", "en", QJsonArray{}
        ) == -1,
        "Size lookup rejects missing approval"
    );

    auto sizeTest=sizedApproval;
    sizeTest.remove("archive_size");

    check(
        approvedArchiveSize(
            entry, "de", "en",
            QJsonArray{sizeTest}
        ) == -1,
        "Missing approved size rejected"
    );

    sizeTest=sizedApproval;
    sizeTest["archive_size"]=0;

    check(
        approvedArchiveSize(
            entry, "de", "en",
            QJsonArray{sizeTest}
        ) == -1,
        "Zero archive size rejected"
    );

    sizeTest["archive_size"]=-1;

    check(
        approvedArchiveSize(
            entry, "de", "en",
            QJsonArray{sizeTest}
        ) == -1,
        "Negative archive size rejected"
    );

    sizeTest["archive_size"]=536870913;

    check(
        approvedArchiveSize(
            entry, "de", "en",
            QJsonArray{sizeTest}
        ) == -1,
        "Excessive archive size rejected"
    );

    sizeTest["archive_size"]=1234.5;

    check(
        approvedArchiveSize(
            entry, "de", "en",
            QJsonArray{sizeTest}
        ) == -1,
        "Fractional archive size rejected"
    );

    sizeTest=sizedApproval;
    sizeTest["approved"]=false;

    check(
        approvedArchiveSize(
            entry, "de", "en",
            QJsonArray{sizeTest}
        ) == -1,
        "Unapproved archive size rejected"
    );

    auto modifiedEntry=entry;
    modifiedEntry["checksum"]=QString(64,'f');

    check(
        approvedArchiveSize(
            modifiedEntry, "de", "en",
            QJsonArray{sizedApproval}
        ) == -1,
        "Changed checksum invalidates size approval"
    );

    QJsonObject attributedApproval{
        {"approved", true},
        {"identity", identity(entry, "de", "en")},
        {"license", "CC-BY-SA-4.0"},
        {"attribution", "Verified creator"},
        {"license_url",
            "https://creativecommons.org/licenses/by-sa/4.0/"}
    };

    const QJsonArray attributedRegistry{
        attributedApproval
    };

    check(
        approvalDetails(
            entry, "de", "en", attributedRegistry
        ).value("license").toString()=="CC-BY-SA-4.0",
        "Approved licence returned"
    );

    check(
        approvalDetails(
            entry, "de", "en", attributedRegistry
        ).value("attribution").toString()=="Verified creator",
        "Approved attribution returned"
    );

    auto spoofed=entry;
    spoofed["attribution"]="Untrusted creator";
    spoofed["license"]="Untrusted licence";

    check(
        approvalDetails(
            spoofed, "de", "en", attributedRegistry
        ).value("attribution").toString()=="Verified creator",
        "Remote attribution cannot override approval"
    );

    spoofed["checksum"]=QString(64,'b');

    check(
        approvalDetails(
            spoofed, "de", "en", attributedRegistry
        ).isEmpty(),
        "Changed model cannot inherit attribution"
    );

    check(
        approvalDetails(
            entry, "en", "de", attributedRegistry
        ).isEmpty(),
        "Attribution requires approved direction"
    );

    check(
        approvalDetails(
            entry, "de", "en", QJsonArray{}
        ).isEmpty(),
        "Missing approval returns no trusted metadata"
    );

    attributedApproval["approved"]=false;

    check(
        approvalDetails(
            entry, "de", "en",
            QJsonArray{attributedApproval}
        ).isEmpty(),
        "Unapproved model returns no trusted attribution"
    );

    int translateLocallyCount=0;

    for(const auto &value:approvedModels()){

        const auto approval=value.toObject();
        const auto id=approval.value("identity").toObject();

        if(id.value("provider").toString()!="translatelocally")
            continue;

        ++translateLocallyCount;

        const QString source=id.value("source").toString();
        const QString target=id.value("target").toString();

        QJsonObject modelEntry{
            {"linguaRepository", "TranslateLocally"},
            {"srcTags", QJsonObject{{source, "Source"}}},
            {"trgTag", target},
            {"shortName", id.value("name")},
            {"url", id.value("url")},
            {"checksum", id.value("archive_sha256")}
        };

        check(
            matches(modelEntry,source,target,approvedModels()),
            "Compiled TranslateLocally identity accepted"
        );

        check(
            approvedArchiveSize(
                modelEntry,source,target,approvedModels()
            ) > 0,
            "TranslateLocally archive size verified"
        );

        const auto details=approvalDetails(
            modelEntry,source,target,approvedModels()
        );

        check(
            details.value("license").toString()=="CC-BY-SA-4.0"
            && !details.value("attribution").toString().isEmpty(),
            "TranslateLocally licence and attribution available"
        );

        modelEntry["checksum"]=QString(64,'0');

        check(
            !matches(modelEntry,source,target,approvedModels()),
            "Modified TranslateLocally identity rejected"
        );
    }

    check(
        translateLocallyCount==31,
        "All 31 TranslateLocally approvals compiled"
    );

    int opusCount=0;

    for(const auto &value:approvedModels()){

        const auto approval=value.toObject();
        const auto id=approval.value("identity").toObject();

        if(id.value("provider").toString()!="opus-mt")
            continue;

        ++opusCount;

        const QString source=id.value("source").toString();
        const QString target=id.value("target").toString();

        QJsonObject modelEntry{
            {"linguaRepository", "OPUS-MT"},
            {"srcTags", QJsonObject{{source, "Source"}}},
            {"trgTag", target},
            {"shortName", id.value("name")},
            {"url", id.value("url")},
            {"checksum", id.value("archive_sha256")}
        };

        check(
            matches(modelEntry,source,target,approvedModels()),
            "Compiled OPUS-MT identity accepted"
        );

        check(
            approvedArchiveSize(
                modelEntry,source,target,approvedModels()
            ) > 0,
            "OPUS-MT archive size verified"
        );

        const auto details=approvalDetails(
            modelEntry,source,target,approvedModels()
        );

        check(
            details.value("license").toString()=="CC-BY-SA-4.0"
            && details.value("attribution").toString()
                .contains("Joerg Tiedemann"),
            "OPUS-MT attribution and licence verified"
        );

        auto changed=modelEntry;
        changed["checksum"]=QString(64,'0');

        check(
            !matches(changed,source,target,approvedModels()),
            "Modified OPUS-MT checksum rejected"
        );

        changed=modelEntry;
        changed["url"]="https://example.com/changed.tar.gz";

        check(
            !matches(changed,source,target,approvedModels()),
            "Modified OPUS-MT URL rejected"
        );

        changed=modelEntry;
        changed["srcTags"]=QJsonObject{{"ja","Japanese"}};

        check(
            !matches(changed,"ja",target,approvedModels()),
            "Unapproved OPUS-MT source language rejected"
        );
    }

    check(
        opusCount==31,
        "All 31 OPUS-MT directional identities compiled"
    );

    check(
        approvedModels().size()==105,
        "All 105 approved translation identities compiled"
    );

    qInfo() << "TOTAL PASSED:" << passed;

    return 0;
}
