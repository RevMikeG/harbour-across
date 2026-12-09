// SPDX-License-Identifier: MPL-2.0
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDebug>
#include <QFile>
#include <QSet>
#include "catalogue.h"

#ifdef ACROSS_INTERNAL_DEVELOPMENT
#error Integration tests must enforce public approvals
#endif

static int passed=0, failed=0;
static void check(bool ok,const QString &label)
{
    if(ok){++passed;qInfo().noquote()<<"PASS:"<<label;}
    else{++failed;qWarning().noquote()<<"FAIL:"<<label;}
}
static bool saveCatalogue(const QJsonArray &entries)
{
    if(!QDir().mkpath(modelRoot())) return false;
    QSaveFile file(modelRoot()+"/catalogue.json");
    const auto data=QJsonDocument(QJsonObject{{"models",entries}}).toJson();
    return file.open(QIODevice::WriteOnly)
        && file.write(data)==data.size() && file.commit();
}
int main(int argc,char **argv)
{
    if(argc!=2) return 2;
    QTemporaryDir temp;
    if(!temp.isValid()) return 2;
    qputenv("HOME",temp.path().toUtf8());
    qputenv("XDG_DATA_HOME",(temp.path()+"/data").toUtf8());
    qputenv("XDG_CONFIG_HOME",(temp.path()+"/config").toUtf8());
    QCoreApplication app(argc,argv);
    app.setOrganizationName("AcrossTesting");
    app.setApplicationName("CatalogueIntegration");
    if(!modelRoot().startsWith(temp.path()+"/")) return 2;
    QFile fixture(QString::fromUtf8(argv[1]));
    if(!fixture.open(QIODevice::ReadOnly)) return 2;
    const auto entries=QJsonDocument::fromJson(fixture.readAll())
        .object().value("models").toArray();
    const auto &approvals=TranslationApproval::approvedModels();
    check(approvals.size()==105,"105 compiled public identities");
    check(!entries.isEmpty(),"Fixture loaded");
    if(!saveCatalogue(entries)) return 2;
    Catalogue catalogue;
    QSet<QString> pairs;
    for(const auto &v:approvals){
        auto id=v.toObject().value("identity").toObject();
        pairs.insert(id.value("source").toString()+"_"+id.value("target").toString());
    }
    for(const auto &pair:pairs){
        auto from=pair.section('_',0,0),to=pair.section('_',1,1);
        auto result=catalogue.find(from,to);
        check(!result.isEmpty(),pair+" discoverable");
        check(TranslationApproval::matches(QJsonObject::fromVariantMap(result),from,to,approvals),pair+" approved selection");
        check(result.value("modelApproved").toBool()
            && !result.value("modelLicense").toString().isEmpty()
            && !result.value("modelAttribution").toString().isEmpty(),pair+" trusted metadata");
    }
    check(!catalogue.find("nb","uk").isEmpty(),"Bokmal source");
    check(catalogue.find("nor","uk").isEmpty(),"Generic Norwegian excluded");
    check(catalogue.find("nn","uk").isEmpty(),"Untested Nynorsk excluded");
    check(!catalogue.find("cs","uk").isEmpty(),"Czech source");
    check(!catalogue.find("sk","uk").isEmpty(),"Slovak source");
    check(!catalogue.find("hbs","en").isEmpty(),"Serbo-Croatian recovered");
    check(!catalogue.find("mt","en").isEmpty(),"Maltese recovered");
    check(catalogue.find("en","en").isEmpty(),"Same language excluded");
    for(const auto &v:approvals){
        auto approval=v.toObject(),id=approval.value("identity").toObject();
        auto provider=id.value("provider").toString();
        auto from=id.value("source").toString(),to=id.value("target").toString();
        auto label=approval.value("id").toString()+" "+from+"->"+to;
        QJsonArray candidates,changed;
        for(const auto &raw:entries){
            auto entry=raw.toObject();
            if(TranslationApproval::provider(entry.value("linguaRepository").toString())!=provider) continue;
            if(provider=="mozilla"){
                if(!entry.value("srcTags").toObject().contains(from)
                    || entry.value("trgTag").toString()!=to) continue;
            }else{
                if(entry.value("shortName")!=id.value("name")
                    || entry.value("url")!=id.value("url")
                    || entry.value("checksum").toString().toLower()!=id.value("archive_sha256").toString()) continue;
            }
            candidates.append(entry);
            if(provider=="mozilla"){
                auto files=entry.value("files").toArray();
                if(!files.isEmpty()){
                    auto f=files.at(0).toObject();
                    f["hash"]=QString(64,'0');
                    files.replace(0,f);entry["files"]=files;
                }
            }else entry["checksum"]=QString(64,'0');
            changed.append(entry);
        }
        if(candidates.isEmpty()){check(false,label+" missing fixture");continue;}
        if(!saveCatalogue(candidates)) return 2;
        Catalogue isolated;
        auto selected=isolated.find(from,to);
        check(!selected.isEmpty() && TranslationApproval::identity(QJsonObject::fromVariantMap(selected),from,to)==id,label+" independently discoverable");
        if(!saveCatalogue(changed)) return 2;
        Catalogue rejected;
        check(rejected.find(from,to).isEmpty(),label+" modified checksum excluded");
    }
    QJsonArray hplt;
    for(const auto &raw:entries)
        if(raw.toObject().value("linguaRepository").toString()=="HPLT") hplt.append(raw);
    check(!hplt.isEmpty(),"HPLT fixture available");
    if(!saveCatalogue(hplt)) return 2;
    Catalogue unapproved;
    check(unapproved.languages().isEmpty(),"Unapproved HPLT excluded");
    qInfo()<<"TOTAL PASSED:"<<passed;
    qInfo()<<"TOTAL FAILED:"<<failed;
    return failed?1:0;
}
