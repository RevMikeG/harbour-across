// SPDX-License-Identifier: MPL-2.0

#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDebug>

#include "modelattribution.h"

static int passed=0;
static int failed=0;

static void check(bool condition,const QString &name)
{
    if(condition){
        ++passed;
        qInfo().noquote()<<"PASS:"<<name;
    }else{
        ++failed;
        qWarning().noquote()<<"FAIL:"<<name;
    }
}

int main(int argc,char **argv)
{
    QCoreApplication app(argc,argv);

    const auto &approvals=
        TranslationApproval::approvedModels();

    check(
        approvals.size()==105,
        "All approved identities available"
    );

    for(const auto &value:approvals){

        const auto approval=value.toObject();
        const auto id=approval.value("identity").toObject();

        const QString provider=id.value("provider").toString();
        const QString from=id.value("source").toString();
        const QString to=id.value("target").toString();

        QString repo;

        if(provider=="mozilla")
            repo="Mozilla";
        else if(provider=="translatelocally")
            repo="TranslateLocally";
        else if(provider=="opus-mt")
            repo="OPUS-MT";
        else
            repo=provider;

        QJsonObject entry{
            {"linguaRepository",repo},
            {"srcTags",QJsonObject{{from,"Source"}}},
            {"trgTag",to},

            // Deliberately untrusted catalogue metadata.
            {"modelLicense","FAKE-LICENCE"},
            {"modelAttribution","FAKE-ATTRIBUTION"}
        };

        if(provider=="mozilla"){
            entry["version"]=id.value("version");
            entry["type"]=id.value("architecture");
            entry["files"]=id.value("files");
            entry["shortName"]=approval.value("id");
        }else{
            entry["shortName"]=id.value("name");
            entry["url"]=id.value("url");
            entry["checksum"]=id.value("archive_sha256");
        }

        const QString label=
            approval.value("id").toString()
            +" "+from+"->"+to;

        const auto record=
            ModelAttribution::create(entry,from,to);

        check(
            record.value("identity").toObject()==id,
            label+" exact identity"
        );

        check(
            record.value("approved_at_installation").toBool(),
            label+" approval recorded"
        );

        check(
            record.value("license")==approval.value("license")
            && record.value("attribution")
                ==approval.value("attribution")
            && record.value("license_url")
                ==approval.value("license_url"),
            label+" trusted licensing metadata"
        );

        QTemporaryDir temp;

        if(!temp.isValid()){
            check(false,label+" temporary directory");
            continue;
        }

        check(
            ModelAttribution::write(temp.path(),record),
            label+" attribution saved"
        );

        check(
            ModelAttribution::read(temp.path(),from,to)
                ==record,
            label+" offline round trip"
        );

        check(
            ModelAttribution::read(temp.path(),"xx",to)
                .isEmpty(),
            label+" wrong direction rejected"
        );

        auto changed=entry;

        if(provider=="mozilla")
            changed["version"]="99.0";
        else
            changed["checksum"]=QString(64,'0');

        const auto unapproved=
            ModelAttribution::create(changed,from,to);

        check(
            !unapproved.isEmpty()
            && !unapproved.value(
                "approved_at_installation").toBool()
            && !unapproved.contains("license")
            && !unapproved.contains("attribution"),
            label+" modified identity not approved"
        );
    }

    QTemporaryDir legacy;

    check(
        ModelAttribution::read(
            legacy.path(),"en","de"
        ).isEmpty(),
        "Legacy model without attribution"
    );

    check(
        !ModelAttribution::write(
            legacy.path(),QJsonObject()
        ),
        "Empty record rejected"
    );

    QFile corrupt(legacy.path()+"/attribution.json");

    if(corrupt.open(QIODevice::WriteOnly)){
        corrupt.write("{invalid JSON");
        corrupt.close();

        check(
            ModelAttribution::read(
                legacy.path(),"en","de"
            ).isEmpty(),
            "Corrupt metadata rejected"
        );
    }else{
        check(false,"Create corrupt test record");
    }

    qInfo()<<"TOTAL PASSED:"<<passed;
    qInfo()<<"TOTAL FAILED:"<<failed;

    return failed==0?0:1;
}
