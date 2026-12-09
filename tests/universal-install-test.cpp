// SPDX-License-Identifier: MPL-2.0
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDebug>
#include "universal.h"

static int passed=0,failed=0;
static void check(bool ok,const QString &label){
    if(ok){++passed;qInfo().noquote()<<"PASS:"<<label;}
    else{++failed;qWarning().noquote()<<"FAIL:"<<label;}
}
static bool clean(){
    return !QFileInfo::exists(universalRoot()) ||
        QDir(universalRoot()).removeRecursively();
}
static bool noStage(){
    return QDir(modelRoot()).entryList(
        QStringList{"universal-stage-*"},
        QDir::Dirs|QDir::NoDotAndDotDot).isEmpty();
}
static void verifyInstalled(int version,const QString &hash){
    check(universalCodes().size()==100,"100 installed language codes");
    QFile f(universalRoot()+"/attribution.json");
    QJsonObject record;
    if(f.open(QIODevice::ReadOnly))
        record=QJsonDocument::fromJson(f.readAll()).object();
    check(record.value("license").toString()=="MIT","MIT licence recorded");
    check(record.value("package_version").toInt()==version,"Correct package version recorded");
    check(record.value("archive_sha256").toString()==hash,"Exact archive identity recorded");
    check(record.value("verified_at_installation").toBool(),"Installation verification recorded");
    check(record.value("revision").toString()=="55c2e61bbf05dfb8d7abccdc3fae6fc8512fd636","Upstream revision recorded");
    check(QFileInfo::exists(universalRoot()+"/LICENSE-M2M100")== (version==2),"Expected licence document layout");
    check(QFileInfo::exists(universalRoot()+"/manifest.json")== (version==2),"Expected distribution manifest layout");
    check(noStage(),"No staging directory remains");
}
int main(int argc,char **argv){
    if(argc!=3)return 2;
    const QString v1=QFileInfo(QString::fromLocal8Bit(argv[1])).absoluteFilePath();
    const QString v2=QFileInfo(QString::fromLocal8Bit(argv[2])).absoluteFilePath();
    QTemporaryDir temp;
    if(!temp.isValid())return 2;
    qputenv("HOME",temp.path().toUtf8());
    qputenv("XDG_DATA_HOME",(temp.path()+"/data").toUtf8());
    QCoreApplication app(argc,argv);
    app.setOrganizationName("AcrossTesting");
    app.setApplicationName("UniversalInstall");
    if(!modelRoot().startsWith(temp.path()+"/"))return 2;
    if(!QFileInfo(v1).isFile()||!QFileInfo(v2).isFile())return 2;
    auto result=installUniversal(v1,QString(64,'0'));
    check(!result.isEmpty(),"Unknown archive identity rejected");
    check(!QFileInfo::exists(universalRoot())&&noStage(),"Unknown identity leaves no installation");
    result=installUniversal(v1,UniversalIdentity::v2Hash());
    check(!result.isEmpty(),"Wrong package identity rejected");
    check(!QFileInfo::exists(universalRoot())&&noStage(),"Wrong identity leaves no installation");
    result=installUniversal(v1,UniversalIdentity::v1Hash());
    check(result.isEmpty(),"Exact v1 archive installed: "+result);
    verifyInstalled(1,UniversalIdentity::v1Hash());
    result=installUniversal(v1,UniversalIdentity::v1Hash());
    check(!result.isEmpty(),"Existing installation protected");
    check(universalCodes().size()==100,"Existing installation remains usable");
    if(!clean())return 2;
#ifdef ACROSS_INTERNAL_DEVELOPMENT
    result=installUniversal(v2,UniversalIdentity::v2Hash());
    check(result.isEmpty(),"Exact v2 archive installed: "+result);
    verifyInstalled(2,UniversalIdentity::v2Hash());
    if(!clean())return 2;
    const QString modified=temp.path()+"/modified.tar.gz";
    if(!QFile::copy(v2,modified))return 2;
    QFile m(modified);
    if(!m.open(QIODevice::ReadWrite)||!m.seek(1024))return 2;
    QByteArray b=m.read(1);
    if(b.size()!=1||!m.seek(1024))return 2;
    b[0]=char(b.at(0)^1);
    if(m.write(b)!=1)return 2;
    m.close();
    result=installUniversal(modified,UniversalIdentity::v2Hash());
    check(result.contains("SHA-256",Qt::CaseInsensitive),"Same-size modified archive rejected by checksum");
    check(!QFileInfo::exists(universalRoot())&&noStage(),"Modified archive leaves no installation");
    if(!QFile::remove(modified))return 2;
#else
    result=installUniversal(v2,UniversalIdentity::v2Hash());
    check(!result.isEmpty(),"Unpublished v2 blocked in production");
    check(!QFileInfo::exists(universalRoot())&&noStage(),"Blocked v2 leaves no installation");
#endif
    QFile truncated(temp.path()+"/truncated.tar.gz");
    if(!truncated.open(QIODevice::WriteOnly)||truncated.write("bad")!=3)return 2;
    truncated.close();
    result=installUniversal(truncated.fileName(),UniversalIdentity::v1Hash());
    check(!result.isEmpty(),"Truncated archive rejected");
    check(!QFileInfo::exists(universalRoot())&&noStage(),"Truncated archive leaves no installation");
    qInfo()<<"TOTAL PASSED:"<<passed;
    qInfo()<<"TOTAL FAILED:"<<failed;
    return failed?1:0;
}
