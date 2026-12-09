// SPDX-License-Identifier: MPL-2.0
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDebug>
#include "mozillaattribution.h"

static int passed=0,failed=0;
static void check(bool ok,const QString &label){
    if(ok){++passed;qInfo().noquote()<<"PASS:"<<label;}
    else{++failed;qWarning().noquote()<<"FAIL:"<<label;}
}
static bool put(const QString &path,const QByteArray &bytes){
    QFile f(path);
    return f.open(QIODevice::WriteOnly|QIODevice::Truncate)
        && f.write(bytes)==bytes.size();
}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    if(argc!=2) return 2;
    QDir root(QString::fromUtf8(argv[1]));
    int models=0;
    const auto &approvals=TranslationApproval::approvedModels();
    for(const auto &v:approvals){
        const auto approval=v.toObject();
        const auto id=approval.value("identity").toObject();
        if(id.value("provider").toString()!="mozilla") continue;
        ++models;
        const auto name=approval.value("id").toString();
        const auto from=id.value("source").toString();
        const auto to=id.value("target").toString();
        QTemporaryDir temp;
        if(!temp.isValid()) return 2;
        QDir dest(temp.path());
        QDir source(root.filePath(name));
        for(const auto &part:id.value("files").toArray()){
            const auto role=part.toObject().value("role").toString();
            const QString filename=role=="model"?"model.intgemm.alphas.bin":
                role=="lex"?"lex.s2t.bin":role+".spm";
            if(!QFile::copy(source.filePath(filename),dest.filePath(filename))){
                qCritical()<<"Cannot copy fixture"<<source.filePath(filename);
                return 2;
            }
        }
        const QString cfg="config.intgemm8bitalpha.yml.bergamot.yml";
        if(!QFile::copy(source.filePath(cfg),dest.filePath(cfg))) return 2;
        auto recover=[&](){return MozillaAttribution::recover(temp.path(),from,to,approvals);};
        const auto record=recover();
        check(!record.isEmpty() && record.value("identity").toObject()==id,name+" exact recovery");
        check(record.value("recovered").toBool() && !record.contains("installed_at")
            && !record.contains("approved_at_installation"),name+" no invented installation history");
        check(record.value("license")==approval.value("license")
            && record.value("attribution")==approval.value("attribution"),name+" trusted attribution");
        check(MozillaAttribution::recover(temp.path(),to,from,approvals).isEmpty(),name+" wrong direction rejected");
        check(ModelAttribution::write(temp.path(),record),name+" persist recovered record");
        check(ModelAttribution::read(temp.path(),from,to)==record,name+" offline record");
        check(recover().isEmpty(),name+" existing record protected");
        if(!QFile::remove(dest.filePath("attribution.json"))) return 2;
        const auto model=dest.filePath("model.intgemm.alphas.bin");
        QFile f(model);
        if(!f.open(QIODevice::ReadWrite)) return 2;
        const QByteArray first=f.read(1);
        if(first.size()!=1 || !f.seek(0)) return 2;
        QByteArray changed=first;
        changed[0]=char(first.at(0)^1);
        if(f.write(changed)!=1) return 2;
        f.close();
        check(recover().isEmpty(),name+" same-size changed model rejected");
        if(!f.open(QIODevice::ReadWrite) || f.write(first)!=1) return 2;
        f.close();
        QFile config(dest.filePath(cfg));
        if(!config.open(QIODevice::Append) || config.write("\n")!=1) return 2;
        config.close();
        check(recover().isEmpty(),name+" changed configuration rejected");
        if(!QFile::remove(dest.filePath(cfg))) return 2;
        if(!QFile::copy(source.filePath(cfg),dest.filePath(cfg))) return 2;
        if(!QFile::remove(dest.filePath("lex.s2t.bin"))) return 2;
        check(recover().isEmpty(),name+" missing shortlist rejected");
    }
    check(models==43,"All 43 Mozilla identities exercised");
    qInfo()<<"TOTAL PASSED:"<<passed;
    qInfo()<<"TOTAL FAILED:"<<failed;
    return failed?1:0;
}
