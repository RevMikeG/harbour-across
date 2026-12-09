// SPDX-License-Identifier: MPL-2.0

#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDebug>
#include <QFile>
#include "modelpaths.h"

static int passed=0,failed=0;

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

static QString createModel(
    const QString &root,const QString &name)
{
    const QString path=root+"/"+name;

    if(!QDir().mkpath(path))
        return {};

    QFile file(
        path+"/config.intgemm8bitalpha.yml.bergamot.yml"
    );

    if(!file.open(QIODevice::WriteOnly))
        return {};

    file.write("test configuration\n");

    return file.fileName();
}

int main(int argc,char **argv)
{
    QTemporaryDir temp;

    if(!temp.isValid())
        return 2;

    qputenv("HOME",temp.path().toUtf8());

    qputenv(
        "XDG_DATA_HOME",
        (temp.path()+"/data").toUtf8()
    );

    QCoreApplication app(argc,argv);

    app.setOrganizationName("AcrossTesting");
    app.setApplicationName("ModelPaths");

    const auto roots=ModelPaths::roots();

    for(const auto &root:roots){
        if(!root.startsWith(temp.path()+"/")){
            qCritical()<<"Unsafe test directory:"<<root;
            return 2;
        }
    }

    check(
        ModelPaths::configuration("en","de").isEmpty(),
        "Missing model"
    );

    const QString modern=createModel(roots[1],"en_de");

    check(
        !modern.isEmpty() &&
        ModelPaths::configuration("en","de")==modern,
        "Current application model"
    );

    const QString legacy=createModel(roots[0],"en_de");

    check(
        !legacy.isEmpty() &&
        ModelPaths::configuration("en","de")==legacy,
        "Existing legacy precedence preserved"
    );

    check(QFile::remove(legacy),"Remove test legacy configuration");

    check(
        ModelPaths::configuration("en","de")==modern,
        "Fallback to current installation"
    );

    const QString compact=createModel(roots[0],"ende");

    check(
        !compact.isEmpty() &&
        ModelPaths::configuration("en","de")==compact,
        "Legacy compact directory supported"
    );

    const QString student=createModel(
        roots[0],"frde.student.tiny11"
    );

    check(
        !student.isEmpty() &&
        ModelPaths::configuration("fr","de")==student,
        "Legacy student model supported"
    );

    check(
        ModelPaths::configuration("de","en").isEmpty(),
        "Reverse direction remains independent"
    );

    check(
        ModelPaths::configuration("en","en").isEmpty(),
        "Same-language request rejected"
    );

    check(
        ModelPaths::configuration("../en","de").isEmpty(),
        "Unsafe source path rejected"
    );

    check(
        ModelPaths::configuration("en","../de").isEmpty(),
        "Unsafe target path rejected"
    );

    qInfo()<<"TOTAL PASSED:"<<passed;
    qInfo()<<"TOTAL FAILED:"<<failed;

    return failed?1:0;
}
