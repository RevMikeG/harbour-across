// SPDX-License-Identifier: MPL-2.0
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDebug>
#include "universalattribution.h"

static int passed=0,failed=0;
static void check(bool ok,const QString &label){
    if(ok){++passed;qInfo().noquote()<<"PASS:"<<label;}
    else{++failed;qWarning().noquote()<<"FAIL:"<<label;}
}
int main(int argc,char **argv){
    if(argc!=2)return 2;
    const QString archive=QFileInfo(QString::fromLocal8Bit(argv[1])).absoluteFilePath();
    QTemporaryDir temp;
    if(!temp.isValid())return 2;
    qputenv("HOME",temp.path().toUtf8());
    qputenv("XDG_DATA_HOME",(temp.path()+"/data").toUtf8());
    QCoreApplication app(argc,argv);
    app.setOrganizationName("AcrossTesting");
    app.setApplicationName("UniversalAttribution");
    if(!modelRoot().startsWith(temp.path()+"/"))return 2;
    check(!UniversalAttribution::recover().isEmpty(),"Missing installation rejected");
    check(UniversalAttribution::read().isEmpty(),"Missing attribution remains unverified");
    const auto error=installUniversal(archive,UniversalIdentity::v1Hash());
    check(error.isEmpty(),"Real v1 archive installed: "+error);
    if(!error.isEmpty())return 1;
    const QString record=universalRoot()+"/attribution.json";
    check(UniversalAttribution::read().value("verified_at_installation").toBool(),"New installation attribution readable");
    check(!UniversalAttribution::recover().isEmpty(),"Existing attribution not overwritten");
    if(!QFile::remove(record))return 2;
    check(universalCodes().size()==100,"Legacy installation remains usable");
    check(UniversalAttribution::read().isEmpty(),"Legacy model initially unverified");
    const QString config=universalRoot()+"/config.json";
    QFile f(config);
    if(!f.open(QIODevice::ReadOnly))return 2;
    const QByteArray original=f.readAll();f.close();
    if(original.isEmpty())return 2;
    QByteArray modified=original;modified[0]=char(modified.at(0)^1);
    if(!f.open(QIODevice::WriteOnly|QIODevice::Truncate)||f.write(modified)!=modified.size())return 2;
    f.close();
    check(!UniversalAttribution::recover().isEmpty(),"Same-size modified runtime file rejected");
    check(!QFileInfo::exists(record),"No attribution created for modified model");
    if(!f.open(QIODevice::WriteOnly|QIODevice::Truncate)||f.write(original)!=original.size())return 2;
    f.close();
    const QString historical=universalRoot()+"/lingua-experimental.json";
    if(!QFile::rename(historical,historical+".saved"))return 2;
    check(!UniversalAttribution::recover().isEmpty(),"Missing historical manifest rejected");
    check(!QFileInfo::exists(record),"No attribution created without historical manifest");
    if(!QFile::rename(historical+".saved",historical))return 2;
    const auto recovery=UniversalAttribution::recover();
    check(recovery.isEmpty(),"Exact legacy runtime files recovered: "+recovery);
    const auto info=UniversalAttribution::read();
    check(info.value("recovered").toBool(),"Recovered status recorded");
    check(info.value("verified_installed_files").toBool(),"Installed files verification recorded");
    check(info.value("license").toString()=="MIT","MIT licence recovered");
    check(info.value("provider").toString()=="Facebook AI / Meta AI","Provider recovered");
    check(!info.contains("archive_sha256"),"Original archive identity not invented");
    check(!info.contains("verified_at_installation"),"Historical installation verification not invented");
    check(!info.contains("installed_at"),"Installation date not invented");
    check(!info.value("recovered_at").toString().isEmpty(),"Recovery timestamp recorded");
    check(universalCodes().size()==100,"All 100 languages retained");
    check(UniversalAttribution::read()==info,"Persistent attribution reread");
    check(!UniversalAttribution::recover().isEmpty(),"Recovered record not overwritten");
    check(UniversalAttribution::read()==info,"Original recovered record preserved");
    qInfo()<<"TOTAL PASSED:"<<passed;
    qInfo()<<"TOTAL FAILED:"<<failed;
    return failed?1:0;
}
