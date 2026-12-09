// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QVariantList>
#include <QMap>
#include <QRegularExpression>
#include <QCryptographicHash>
#include <QTemporaryFile>
#include <QQueue>
#include <QtConcurrent/QtConcurrentRun>
#include <QFutureWatcher>
#include "modelinstall.h"
#include "modelpaths.h"
#include "mozillaattribution.h"
#include "universal.h"
#include "languagenames.h"
#include "translationapproval.h"
#include "translationallowlist.generated.h"
#include "translationmappings.generated.h"
#include <QDirIterator>
#include <QSettings>
#include <QLocale>
#include <algorithm>
#include <QTimer>
#include <QStorageInfo>
#include <QElapsedTimer>
class Catalogue: public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList languages READ languages NOTIFY catalogueChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(double progress READ progress NOTIFY changed)
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(QVariantList installedPacks READ installedPacks NOTIFY inventoryChanged)
    Q_PROPERTY(QString installedStorage READ installedStorage NOTIFY inventoryChanged)
    Q_PROPERTY(QString removalStatus READ removalStatus NOTIFY inventoryChanged)
    Q_PROPERTY(QVariantList installedLanguages READ installedLanguages NOTIFY inventoryChanged)
    Q_PROPERTY(QString transfer READ transfer NOTIFY changed)
    Q_PROPERTY(bool universalInstalled READ universalInstalled NOTIFY inventoryChanged)
    Q_PROPERTY(QString universalStorage READ universalStorage NOTIFY inventoryChanged)
    Q_PROPERTY(bool universalPresent READ universalPresent NOTIFY inventoryChanged)
public:
    explicit Catalogue(QObject *parent=nullptr):QObject(parent){
        QFile cache(modelRoot()+"/catalogue.json");
        if(cache.open(QIODevice::ReadOnly)&&cache.size()<8388608) {
            auto array=QJsonDocument::fromJson(cache.readAll()).object().value("models").toArray();
            if(!array.isEmpty()){
                for(auto v:array){
                    auto o=v.toObject();
                    QString repo=o.value("linguaRepository").toString("TranslateLocally");
                    if(repo!="TranslateLocally"&&repo!="OPUS-MT"&&repo!="HPLT"&&repo!="Mozilla")continue;
                    o["linguaRepository"]=repo;
                    repositories[repo].append(o);
                }
                mergeRepositories();message=tr("Saved catalogue — refresh for updates");
            }
        }
    }
    QString transfer()const {
        if(received<=0)return QString();
        QString s=QString::number(received/1048576.0,'f',1)+" MiB";
        if(expected>0)s+=" / "+QString::number(expected/1048576.0,'f',1)+" MiB";
        return s;
    }
    Q_INVOKABLE QString savedLanguage(QString key,QString fallback)const{
        return QSettings("uk.thegreens","Across").value("languages/"+key,fallback).toString();
    }
    Q_INVOKABLE void saveLanguages(QString from,QString to){
        QSettings s("uk.thegreens","Across");s.setValue("languages/from",from);s.setValue("languages/to",to);
    }
    Q_INVOKABLE QString languageName(QString code)const {
        for(const auto &item:langs){auto m=item.toMap();if(m.value("code").toString()==code)return LanguageNames::display(code,m.value("name").toString());}
        return LanguageNames::display(code);
    }
    QVariantList installedPacks()const{
        QVariantList result;
        QStringList seen;
        const QString legacy=QDir::homePath()+"/.local/share/harbour-across/models";
        const QStringList roots={modelRoot(),legacy};
        for(const QString &root:roots){
            QDir d(root);
            const QStringList dirs=d.entryList(QDir::Dirs|QDir::NoDotAndDotDot|QDir::NoSymLinks);
            for(const QString &name:dirs){
                QString from,to;
                auto match=QRegularExpression("^([a-zA-Z0-9-]{2,16})_([a-zA-Z0-9-]{2,16})$").match(name);
                auto old=QRegularExpression("^([a-z]{2})([a-z]{2})(?:\\.student\\.tiny11)?$").match(name);
                if(match.hasMatch()){from=match.captured(1);to=match.captured(2);}
                else if(old.hasMatch()){from=old.captured(1);to=old.captured(2);}
                else continue;
                QString path=QFileInfo(d.filePath(name)).canonicalFilePath();
                if(path.isEmpty())continue;
                if(!QFileInfo(path+"/config.intgemm8bitalpha.yml.bergamot.yml").isReadable())continue;
                if(seen.contains(path))continue;
                seen.append(path);
                qint64 bytes=0;
                QDirIterator it(path,QDir::Files|QDir::NoSymLinks,QDirIterator::Subdirectories);
                while(it.hasNext()){it.next();bytes+=it.fileInfo().size();}
                result.append(QVariantMap{{"from",from},{"to",to},{"name",languageName(from)+" → "+languageName(to)},{"size",QString::number(bytes/1048576.0,'f',1)+" MiB"},{"bytes",QVariant::fromValue(bytes)},{"path",path},{"managed",true},{"legacy",!match.hasMatch()||root!=modelRoot()}});
            }
        }
        sortByName(result);return result;
    }
    bool universalPresent()const{return QFileInfo::exists(universalRoot());}
    bool universalInstalled()const{return !universalCodes().isEmpty();}
    QString universalStorage()const{qint64 bytes=0;QDirIterator i(universalRoot(),QDir::Files|QDir::NoSymLinks,QDirIterator::Subdirectories);while(i.hasNext()){i.next();bytes+=i.fileInfo().size();}return QString::number(bytes/1048576.0,'f',1)+" MiB";}
    Q_INVOKABLE void importUniversal(QString path,QString hash){
        if(loading||universalPresent())return;
        if(path.startsWith("file:"))path=QUrl(path).toLocalFile();
        loading=true;fraction=0;received=expected=0;message=tr("Verifying archive");emit changed();
        runUniversalInstall(path,hash.trimmed(),nullptr);
    }
    Q_INVOKABLE void downloadUniversal(){
        if(loading||universalPresent())return;
        if(!QDir().mkpath(modelRoot())){message=tr("Cannot create model storage");emit changed();return;}
        QStorageInfo storage(modelRoot());
        if(storage.isValid()&&storage.bytesAvailable()<qint64(1200)*1048576){message=tr("At least 1.2 GiB free storage is required");emit changed();return;}
        loading=true;fraction=0;received=expected=0;message=tr("Checking GitHub model release…");emit changed();
        QNetworkRequest req(QUrl("https://api.github.com/repos/RevMikeG/lingua-models/releases/tags/m2m100-418m-int8-v1"));
        req.setRawHeader("Accept","application/vnd.github+json");
        req.setRawHeader("User-Agent","Across-Sailfish");
        auto reply=net.get(req);
        QTimer::singleShot(45000,reply,[reply]{if(reply->isRunning())reply->abort();});
        connect(reply,&QNetworkReply::finished,this,[this,reply]{
            QByteArray data=reply->readAll();
            bool ok=reply->error()==QNetworkReply::NoError&&reply->url().scheme()=="https"&&data.size()<1048576;
            reply->deleteLater();
            if(!ok){fail(tr("GitHub model release not available"));return;}
            auto release=QJsonDocument::fromJson(data).object();
            if(release.value("draft").toBool()||release.value("tag_name").toString()!="m2m100-418m-int8-v1"){fail(tr("Unexpected model release"));return;}
            for(auto v:release.value("assets").toArray()){
                auto asset=v.toObject();
                if(asset.value("name").toString()!="m2m100-418m-int8.tar.gz")continue;
                const QString hash=asset.value("digest").toString();
                const qint64 size=qint64(asset.value("size").toDouble());
                const QString url="https://github.com/RevMikeG/lingua-models/releases/download/m2m100-418m-int8-v1/m2m100-418m-int8.tar.gz";
                if(!hash.startsWith("sha256:")||!validHash(hash.mid(7))||size<=0||size>1073741824||asset.value("browser_download_url").toString()!=url){fail(tr("Missing or invalid GitHub asset verification metadata"));return;}
                fetchUniversalAsset(url,hash.mid(7),size);return;
            }
            fail(tr("Universal model archive not published yet"));
        });
    }
    Q_INVOKABLE void removeUniversal(){if(loading)return;QFileInfo info(universalRoot());if(info.isSymLink())return;bool ok=!info.exists()||QDir(universalRoot()).removeRecursively();message=ok?tr("Universal pack removed"):tr("Could not remove universal pack");++generation;emit inventoryChanged();emit changed();}
    QVariantList installedLanguages()const{
        QMap<QString,QString> names;
        for(const auto &v:installedPacks()){
            auto m=v.toMap();for(const QString &key: {QString("from"),QString("to")}){
                QString code=m.value(key).toString();names[code]=languageName(code);
            }
        }
        for(const QString &code:universalCodes())names[code]=languageName(code);
        QVariantList result;
        for(auto i=names.begin();i!=names.end();++i)result.append(QVariantMap{{"code",i.key()},{"name",i.value()}});
        sortByName(result);return result;
    }
    QString installedStorage()const{
        qint64 bytes=0;
        const auto packs=installedPacks();
        for(const auto &v:packs)bytes+=v.toMap().value("bytes").toLongLong();
        return QString::number(bytes/1048576.0,'f',1)+" MiB";
    }
    QString removalStatus()const{return removalMessage;}
    Q_INVOKABLE void removeModel(QString from,QString to,bool both){
        if(loading||!validCode(from)||!validCode(to)||from==to)return;
        bool ok=true,found=false;
        const QStringList roots={modelRoot(),QDir::homePath()+"/.local/share/harbour-across/models"};
        QStringList seen;
        for(const QString &root:roots){
            if(!QFileInfo(root).isDir()||QFileInfo(root).isSymLink())continue;
            const QString canonicalRoot=QFileInfo(root).canonicalFilePath();
            for(int i=0;i<(both?2:1);++i){
                const QString a=i?to:from,b=i?from:to;
                QStringList names={a+"_"+b};
                if(a.size()==2&&b.size()==2)names<<a+b<<a+b+".student.tiny11";
                for(const QString &name:names){
                    QFileInfo info(QDir(root).filePath(name));
                    if(!info.isDir()||info.isSymLink())continue;
                    const QString path=info.canonicalFilePath();
                    if(path.isEmpty()||QFileInfo(path).absolutePath()!=canonicalRoot||seen.contains(path))continue;
                    const QFileInfo cfg(path+"/config.intgemm8bitalpha.yml.bergamot.yml");
                    if(!cfg.isFile()||cfg.isSymLink()||!cfg.isReadable())continue;
                    seen.append(path);found=true;
                    // QDir removes symlink entries themselves, never their targets.
                    if(!QDir(path).removeRecursively())ok=false;
                }
            }
        }
        ++generation;
        removalMessage=ok?(found?tr("Selected model files removed"):tr("No matching model files found")):tr("Could not remove all model files");
        message=removalMessage;
        emit inventoryChanged();emit changed();
    }
    QVariantList languages() const{return langs;}
    bool busy()const{return loading;}
    QString status()const{return message;}
    double progress()const{return fraction;}
    int revision()const{return generation;}
    ~Catalogue(){if(watcher.isRunning())watcher.waitForFinished();}
    Q_INVOKABLE void refresh(){
        if(loading)return;
        loading=true;fraction=0;received=expected=0;refreshErrors.clear();
        pendingRepos=4;
        message=tr("Fetching four model repositories…");emit changed();
        fetchRepository("TranslateLocally","https://translatelocally.com/models.json");
        fetchRepository("OPUS-MT","https://object.pouta.csc.fi/OPUS-MT-models/app/models.json");
        fetchRepository("HPLT","https://raw.githubusercontent.com/hplt-project/bitextor-mt-models/refs/heads/main/models.json");
        fetchMozilla();
    }
    Q_INVOKABLE QVariantMap find(QString from,QString to)const{
        if(from==to)return {};
        QJsonObject best;
        for(auto v:entries){
            auto o=v.toObject();
            if(!o.value("srcTags").toObject().contains(from)||o.value("trgTag").toString()!=to)continue;
            if(o.value("linguaRepository").toString()!="Mozilla"&&(QUrl(o.value("url").toString()).scheme()!="https" || !QRegularExpression("^[a-fA-F0-9]{64}$").match(o.value("checksum").toString()).hasMatch()))continue;
            if(!permittedDownload(o,from,to))continue;
            const bool tiny=o.value("type").toString().contains("tiny",Qt::CaseInsensitive);
            const bool bestTiny=best.value("type").toString().contains("tiny",Qt::CaseInsensitive);
            if(best.isEmpty()||(!bestTiny&&tiny&&o.value("linguaRepository").toString()!="Mozilla"))best=o;
        }
        if(best.isEmpty())return {};

        QVariantMap result=best.toVariantMap();

        // Never trust licensing metadata supplied by
        // the upstream or locally cached catalogue.
        const auto approval=TranslationApproval::approvalDetails(
            best,from,to,
            TranslationApproval::approvedModels()
        );

        result["modelApproved"]=!approval.isEmpty();
        result["modelLicense"]=approval.value("license").toString();
        result["modelAttribution"]=approval.value("attribution").toString();
        result["modelLicenseUrl"]=approval.value("license_url").toString();

        return result;
    }
    Q_INVOKABLE QVariantList partners(const QString &first) const {
        QVariantList result;
        if(!validCode(first))return result;
        for(const auto &item:langs){
            const QString code=item.toMap().value("code").toString();
            if(code!=first&&(!find(first,code).isEmpty()||!find(code,first).isEmpty()))
                result.append(item);
        }
        return result;
    }
    Q_INVOKABLE QVariantMap installedModelInfo(
        const QString &from,const QString &to,
        const QString &installationPath=QString()) const
    {
        if(!validCode(from)||!validCode(to)||from==to)
            return {};

        const QString activeConfig=
            ModelPaths::configuration(from,to);

        QString config=activeConfig;

        if(!installationPath.isEmpty()){

            bool found=false;

            const QStringList names={
                from+"_"+to,
                from+to,
                from+to+".student.tiny11"
            };

            for(const QString &root:ModelPaths::roots()){
                for(const QString &name:names){

                    const QFileInfo candidate(root+"/"+name);

                    if(!candidate.isDir()||candidate.isSymLink())
                        continue;

                    if(candidate.canonicalFilePath()!=installationPath)
                        continue;

                    config=candidate.absoluteFilePath()
                        +"/config.intgemm8bitalpha.yml.bergamot.yml";

                    found=QFileInfo(config).isFile()
                        && QFileInfo(config).isReadable();

                    if(found)break;
                }

                if(found)break;
            }

            if(!found)return {};
        }

        if(config.isEmpty())
            return {};

        const QString path=
            QFileInfo(config).absolutePath();

        auto record=ModelAttribution::read(path,from,to);

        if(record.isEmpty()){
            const auto recovered=MozillaAttribution::recover(
                path,from,to,
                TranslationApproval::approvedModels()
            );
            if(!recovered.isEmpty() &&
               ModelAttribution::write(path,recovered))
                record=recovered;
        }

        QVariantMap result;
        result["installedModel"]=true;

        result["activeInstallation"]=
            QFileInfo(config).canonicalFilePath()==
            QFileInfo(activeConfig).canonicalFilePath();
        result["attributionRecorded"]=!record.isEmpty();

        if(record.isEmpty())
            return result;

        result["linguaRepository"]=
            record.value("provider").toString();

        result["shortName"]=
            record.value("model").toString();

        result["attributionRecovered"]=record.value("recovered").toBool();
        result["approvedAtInstallation"]=
            record.value("approved_at_installation").toBool();

        result["modelLicense"]=
            record.value("license").toString();

        result["modelAttribution"]=
            record.value("attribution").toString();

        result["modelLicenseUrl"]=
            record.value("license_url").toString();

        result["installedAt"]=
            record.value("installed_at").toString();

        bool currentlyApproved=false;

        for(const auto &value:
            TranslationApproval::approvedModels()){

            const auto approval=value.toObject();

            if(approval.value("approved").toBool() &&
               approval.value("identity").toObject()==
                   record.value("identity").toObject()){
                currentlyApproved=true;
                break;
            }
        }

        result["modelApproved"]=currentlyApproved;

        return result;
    }


    Q_INVOKABLE bool installed(QString from,QString to) const {
        return !ModelPaths::configuration(from,to).isEmpty();
    }
    Q_INVOKABLE void downloadPair(QString from,QString to){
        if(loading||from==to||!validCode(from)||!validCode(to))return;
        queue.clear();
        for(int i=0;i<2;++i){
            QString a=i?to:from,b=i?from:to;
            if(installed(a,b))continue;
            auto item=find(a,b);
            if(!item.isEmpty()){item["from"]=a;item["to"]=b;queue.enqueue(item);}
        }
        if(queue.isEmpty()){message=tr("No missing verified direct models available");emit changed();return;}
        loading=true;next();
    }
signals:void changed();
    void catalogueChanged();
    void inventoryChanged();
private:
    static bool permittedDownload(
        const QJsonObject &entry,
        const QString &from,
        const QString &to)
    {
#ifdef ACROSS_INTERNAL_DEVELOPMENT
        return !TranslationApproval::identity(
            entry, from, to
        ).isEmpty();
#else
        return TranslationApproval::matches(
            entry, from, to,
            TranslationApproval::approvedModels()
        );
#endif
    }

    static QJsonObject permittedEntry(QJsonObject entry)
    {
        QJsonObject tags=entry.value("srcTags").toObject();
        QJsonObject accepted;
        const QString to=entry.value("trgTag").toString();

        for(auto i=tags.begin();i!=tags.end();++i){
            if(permittedDownload(entry,i.key(),to))
                accepted.insert(i.key(),i.value());
        }

        if(accepted.isEmpty())return {};

        entry["srcTags"]=accepted;
        return entry;
    }

    static void sortByName(QVariantList &list){
        std::sort(list.begin(),list.end(),[](const QVariant &a,const QVariant &b){
            const auto x=a.toMap(),y=b.toMap();
            int cmp=QString::localeAwareCompare(x.value("name").toString().toCaseFolded(),y.value("name").toString().toCaseFolded());
            if(cmp!=0)return cmp<0;
            return x.value("code").toString()<y.value("code").toString();
        });
    }
    static QString displayName(const QString &code){return LanguageNames::display(code);}
    static bool validHash(const QString &s){return QRegularExpression("^[a-fA-F0-9]{64}$").match(s).hasMatch();}
    static QString mozillaRegistry(){return "https://firefox.settings.services.mozilla.com/v1/buckets/main/collections/translations-models-v2/records";}
    QJsonArray mozillaRows;
    QString mozillaBase;
    QStringList mozillaPages;
    std::shared_ptr<QTemporaryDir> mozillaTemp;
    QVariantMap mozillaItem;
    QVariantList mozillaFiles;
    int mozillaIndex=0;
    qint64 mozillaDone=0,mozillaTotal=0;
    void runUniversalInstall(QString path,QString hash,QTemporaryFile *file){
        message=tr("Verifying archive");fraction=0;received=expected=0;emit changed();
        connect(&watcher,&QFutureWatcher<QString>::finished,this,[this,file]{
            QString error=watcher.result();watcher.disconnect(this);if(file)file->deleteLater();
            loading=false;fraction=error.isEmpty()?1:0;message=error.isEmpty()?tr("Universal pack installed"):error;
            ++generation;emit inventoryChanged();emit changed();
        });
        watcher.setFuture(QtConcurrent::run([this,path,hash]{
            QElapsedTimer timer;timer.start();QString previous;
            return installUniversal(path,hash,[this,&timer,&previous](QString stage,double progress){
                if(stage==previous&&timer.elapsed()<200&&progress<1)return;
                previous=stage;timer.restart();
                QMetaObject::invokeMethod(this,"universalProgress",Qt::QueuedConnection,Q_ARG(QString,stage),Q_ARG(double,progress));
            });
        }));
    }
    Q_SLOT void universalProgress(QString stage,double value){
        if(!loading)return;
        message=stage;fraction=qBound(0.0,value,1.0);emit changed();
    }
    void fetchUniversalAsset(QString url,QString hash,qint64 size){
        auto file=new QTemporaryFile(modelRoot()+"/universal-download-XXXXXX",this);
        if(!file->open()){file->deleteLater();fail(tr("Cannot create model download file"));return;}
        auto bad=std::make_shared<bool>(false);
        QNetworkRequest req{QUrl(url)};
        req.setAttribute(QNetworkRequest::FollowRedirectsAttribute,true);
        req.setRawHeader("User-Agent","Across-Sailfish");
        auto reply=net.get(req);
        message=tr("Downloading universal pack from GitHub");received=0;expected=size;fraction=0;emit changed();
        connect(reply,&QNetworkReply::readyRead,this,[reply,file,bad,size]{
            QByteArray bytes=reply->readAll();
            if(file->size()+bytes.size()>size||file->write(bytes)!=bytes.size()){*bad=true;reply->abort();}
        });
        connect(reply,&QNetworkReply::downloadProgress,this,[this,size](qint64 done,qint64){
            received=qMax(qint64(0),done);expected=size;fraction=qBound(0.0,double(received)/size,1.0);emit changed();
        });
        connect(reply,&QNetworkReply::finished,this,[this,reply,file,bad,size,hash]{
            QByteArray tail=reply->readAll();
            if(file->size()+tail.size()>size||file->write(tail)!=tail.size())*bad=true;
            bool ok=!*bad&&reply->error()==QNetworkReply::NoError&&reply->url().scheme()=="https"&&file->size()==size;
            reply->deleteLater();file->close();
            if(!ok){file->deleteLater();fail(tr("Universal download failed or size mismatch"));return;}
            runUniversalInstall(file->fileName(),hash,file);
        });
    }
    QString removalMessage;
    QMap<QString,QJsonArray> repositories;
    QStringList refreshErrors;
    int pendingRepos=0;
    static QString normalizeCode(QString code){
        code=code.toLower();
        static const QMap<QString,QString> aliases={
            {"eng","en"},{"deu","de"},{"ger","de"},{"fra","fr"},{"fre","fr"},
            {"fin","fi"},{"swe","sv"},{"ukr","uk"},{"dan","da"},{"nob","nb"},
            {"tur","tr"},{"bul","bg"},{"hun","hu"},{"ron","ro"},{"rum","ro"},
            {"lit","lt"},{"pol","pl"},{"rus","ru"},{"ces","cs"},{"cze","cs"},
            {"slk","sk"},{"slo","sk"},{"est","et"},{"lav","lv"},{"spa","es"},
            {"ita","it"},{"por","pt"},{"nld","nl"},{"dut","nl"},{"ell","el"},
            {"gre","el"},{"hrv","hr"},{"srp","sr"},{"slv","sl"},{"ara","ar"},
            {"heb","he"},{"jpn","ja"},{"kor","ko"},{"zho","zh"},{"chi","zh"},
            {"hin","hi"},{"ind","id"},{"cat","ca"},{"eus","eu"},{"glg","gl"},
            {"isl","is"},{"gle","ga"},{"cym","cy"},{"bel","be"},{"mkd","mk"}
        };
        return aliases.value(code,code);
    }
    static QJsonObject normalizeEntry(QJsonObject o,const QString &repo){
        if(repo=="Mozilla")return validateMozillaEntry(o)?o:QJsonObject();
        QJsonObject tags=o.value("srcTags").toObject();
        QString target=o.value("trgTag").toString();
        // Recover missing language tags only for exact
        // independently verified translation archives.
        if(repo=="TranslateLocally" &&
           (tags.isEmpty()||target.isEmpty())){

            for(const auto &value:
                TranslationApproval::languageMappings()){

                const auto mapping=value.toObject();

                if(mapping.value("provider").toString()!=repo)
                    continue;

                if(mapping.value("name")!=o.value("shortName"))
                    continue;

                if(mapping.value("url")!=o.value("url"))
                    continue;

                if(mapping.value("checksum").toString()!=
                   o.value("checksum").toString().toLower())
                    continue;

                const QString source=
                    mapping.value("source").toString();

                const QString expectedTarget=
                    mapping.value("target").toString();

                // Never extend or override conflicting
                // explicit upstream language metadata.
                if(!tags.isEmpty() &&
                   (tags.size()!=1 ||
                    !tags.contains(source)))
                    continue;

                if(!target.isEmpty() &&
                   normalizeCode(target)!=expectedTarget)
                    continue;

                if(tags.isEmpty())
                    tags.insert(
                        source,displayName(source)
                    );

                if(target.isEmpty())
                    target=expectedTarget;

                break;
            }
        }

        // Older OPUS entries encode ISO 639-3 source and target in shortName.
        if(repo=="OPUS-MT"){
            auto m=QRegularExpression("^([a-z]{3})-([a-z]{3})-").match(o.value("shortName").toString());
            if(m.hasMatch()){
                if(tags.isEmpty())tags.insert(m.captured(1),o.value("src"));
                if(target.isEmpty())target=m.captured(2);
            }
        }
        // The audited North Germanic OPUS-MT model
        // advertises generic Norwegian. Across has tested
        // Bokmal specifically, not Nynorsk.
        if(repo=="OPUS-MT" &&
           o.value("shortName").toString()=="gmq-ukr-tiny" &&
           o.value("checksum").toString().toLower()==
               "6409239c1efe7a69c8d1b7fec8c0eeaee246faed85e4ddfc1ecdac0aa9ea025c" &&
           normalizeCode(target)=="uk" &&
           tags.contains("nor")){

            tags.remove("nor");
            tags.insert("nb","Norwegian (Bokmål)");
        }

        QJsonObject normalized;
        for(auto i=tags.begin();i!=tags.end();++i){
            const QString key=normalizeCode(i.key());
            if(validCode(key))normalized.insert(key,i.value());
        }
        // Correct an upstream HPLT catalogue typo without changing the language code.
        if(repo=="HPLT"&&normalized.contains("gl"))normalized["gl"]="Galician";
        // The upstream HPLT catalogue incorrectly labels the
        // zsm-eng model as Malayalam. Its upstream documentation
        // identifies it as Malay-English.
        if(repo=="HPLT" &&
           o.value("checksum").toString().toLower()==
               "e800511b71e00ed97587efefc0670362165f351a6868dbde70a2edeff3718663" &&
           o.value("url").toString()==
               "https://object.pouta.csc.fi/HPLT-bitextor-models/zsm-eng.tar.gz" &&
           normalized.size()==1 && normalized.contains("ml")){
            normalized.remove("ml");
            normalized.insert("ms","Malay");
        }
        target=normalizeCode(target);
        if(normalized.isEmpty()||!validCode(target))return {};
        if(QUrl(o.value("url").toString()).scheme()!="https"||
            !QRegularExpression("^[a-fA-F0-9]{64}$").match(o.value("checksum").toString()).hasMatch())return {};
        o["srcTags"]=normalized;o["trgTag"]=target;o["linguaRepository"]=repo;
        return o;
    }
    void mergeRepositories(){
        QJsonArray merged;
        // Keep TranslateLocally first to preserve the previously working choices.
        const QStringList order={"TranslateLocally","OPUS-MT","HPLT","Mozilla"};
        for(const QString &repo:order){
            for(auto v:repositories.value(repo)){
                auto o=normalizeEntry(v.toObject(),repo);
                o=permittedEntry(o);
                if(!o.isEmpty())merged.append(o);
            }
        }
        loadCatalogue(merged);
    }
    void fetchRepository(const QString &repo,const QString &url){
        QNetworkRequest req{QUrl(url)};
        req.setAttribute(QNetworkRequest::FollowRedirectsAttribute,true);
        auto reply=net.get(req);
        connect(reply,&QNetworkReply::finished,this,[this,reply,repo]{
            QJsonArray array;
            if(reply->error()==QNetworkReply::NoError&&reply->url().scheme()=="https"){
                QByteArray data=reply->readAll();
                if(data.size()<8388608)array=QJsonDocument::fromJson(data).object().value("models").toArray();
            }
            reply->deleteLater();
            QJsonArray accepted;
            for(auto v:array){
                auto o=normalizeEntry(v.toObject(),repo);
                if(!o.isEmpty())accepted.append(o);
            }
            finishRepository(repo,accepted);
        });
    }
    void finishRepository(const QString &repo,const QJsonArray &accepted){
        if(accepted.isEmpty())refreshErrors.append(repo);
        else repositories[repo]=accepted;
        if(--pendingRepos>0)return;
        mergeRepositories();
        if(!entries.isEmpty()&&QDir().mkpath(modelRoot())){
            QSaveFile cache(modelRoot()+"/catalogue.json");
            QJsonObject obj;obj["models"]=entries;
            QByteArray data=QJsonDocument(obj).toJson(QJsonDocument::Compact);
            if(cache.open(QIODevice::WriteOnly)&&cache.write(data)==data.size())cache.commit();
        }
        loading=false;
        message=tr("%1 model entries across %2 repositories").arg(entries.size()).arg(repositories.size());
        if(!refreshErrors.isEmpty())message+=tr(" · Refresh failed: %1 (saved entries retained)").arg(refreshErrors.join(", "));
        emit inventoryChanged();emit catalogueChanged();emit changed();
    }
    static bool validateMozillaEntry(const QJsonObject &o){
        if(o.value("linguaRepository").toString()!="Mozilla"||o.value("version").toString()!="3.0"||o.value("type").toString()!="tiny")return false;
        const auto tags=o.value("srcTags").toObject();
        if(tags.size()!=1||!validCode(tags.keys().first())||!validCode(o.value("trgTag").toString())||tags.keys().first()==o.value("trgTag").toString())return false;
        QStringList roles;
        qint64 total=0;
        for(auto v:o.value("files").toArray()){
            auto f=v.toObject();QString role=f.value("role").toString();
            if(roles.contains(role)||!validHash(f.value("hash").toString())||!validHash(f.value("rawHash").toString()))return false;
            const QUrl url(f.value("url").toString());
            if(url.scheme()!="https"||url.host()!="firefox-settings-attachments.cdn.mozilla.net")return false;
            qint64 size=qint64(f.value("size").toDouble()),raw=qint64(f.value("rawSize").toDouble());
            if(size<=0||raw<=0||size>536870912||raw>536870912)return false;
            total+=raw;roles.append(role);
        }
        roles.sort();
        const QStringList shared={"lex","model","vocab"},split={"lex","model","srcvocab","trgvocab"};
        return total<=1073741824&&(roles==shared||roles==split);
    }
    void fetchMozilla(){
        mozillaRows=QJsonArray();mozillaPages.clear();
        auto reply=net.get(QNetworkRequest(QUrl("https://firefox.settings.services.mozilla.com/v1/")));
        QTimer::singleShot(45000,reply,[reply]{if(reply->isRunning())reply->abort();});
        connect(reply,&QNetworkReply::finished,this,[this,reply]{
            bool ok=reply->error()==QNetworkReply::NoError&&reply->url().scheme()=="https";
            auto doc=QJsonDocument::fromJson(reply->readAll()).object();reply->deleteLater();
            mozillaBase=doc.value("capabilities").toObject().value("attachments").toObject().value("base_url").toString();
            QUrl base(mozillaBase);
            if(!ok||base.scheme()!="https"||base.host()!="firefox-settings-attachments.cdn.mozilla.net"){finishRepository("Mozilla",{});return;}
            if(!mozillaBase.endsWith("/"))mozillaBase+="/";
            fetchMozillaPage(mozillaRegistry());
        });
    }
    void fetchMozillaPage(const QString &url){
        if(!url.startsWith(mozillaRegistry())||mozillaPages.contains(url)||mozillaPages.size()>=100){finishRepository("Mozilla",{});return;}
        mozillaPages.append(url);
        auto reply=net.get(QNetworkRequest(QUrl(url)));
        QTimer::singleShot(45000,reply,[reply]{if(reply->isRunning())reply->abort();});
        connect(reply,&QNetworkReply::finished,this,[this,reply,url]{
            bool ok=reply->error()==QNetworkReply::NoError&&reply->url().scheme()=="https";
            QByteArray bytes=reply->readAll();
            auto doc=QJsonDocument::fromJson(bytes).object();
            QString nextPage=QString::fromUtf8(reply->rawHeader("Next-Page"));reply->deleteLater();
            if(!ok||bytes.size()>16777216||!doc.value("data").isArray()){finishRepository("Mozilla",{});return;}
            for(auto v:doc.value("data").toArray())mozillaRows.append(v);
            if(mozillaRows.size()>10000){finishRepository("Mozilla",{});return;}
            if(!nextPage.isEmpty()){fetchMozillaPage(QUrl(url).resolved(QUrl(nextPage)).toString());return;}
            QMap<QString,QJsonObject> groups;QStringList ambiguous;
            for(auto v:mozillaRows){
                auto row=v.toObject();QString src=normalizeCode(row.value("sourceLanguage").toString()),trg=normalizeCode(row.value("targetLanguage").toString());
                QString role=row.value("fileType").toString();
                if(!validCode(src)||!validCode(trg)||src==trg||row.value("version").toString()!="3.0"||row.value("architecture").toString()!="tiny")continue;
                const QStringList allowed={"model","lex","vocab","srcvocab","trgvocab"};
                if(!allowed.contains(role))continue;
                auto att=row.value("attachment").toObject();QString loc=att.value("location").toString();
                if(loc.isEmpty()||loc.startsWith("/")||loc.contains(":")||loc.split("/").contains(".."))continue;
                QJsonObject f{{"role",role},{"url",QUrl(mozillaBase).resolved(QUrl(loc)).toString()},{"hash",att.value("hash")},{"size",att.value("size")},{"rawHash",row.value("decompressedHash")},{"rawSize",row.value("decompressedSize")}};
                QString key=src+"_"+trg;
                auto g=groups.value(key);
                if(g.isEmpty())g=QJsonObject{{"srcTags",QJsonObject{{src,displayName(src)}}},{"trgTag",trg},{"trg",displayName(trg)},{"type","tiny"},{"version","3.0"},{"linguaRepository","Mozilla"},{"url",mozillaRegistry()}};
                auto fs=g.value("files").toArray();
                for(auto old:fs)if(old.toObject().value("role").toString()==role)ambiguous.append(key);
                fs.append(f);g["files"]=fs;groups[key]=g;
            }
            QJsonArray accepted;
            for(auto i=groups.begin();i!=groups.end();++i)if(!ambiguous.contains(i.key())&&validateMozillaEntry(i.value()))accepted.append(i.value());
            mozillaRows=QJsonArray();finishRepository("Mozilla",accepted);
        });
    }
    void startMozilla(const QVariantMap &item){
        if(!validateMozillaEntry(QJsonObject::fromVariantMap(item))){fail(tr("Invalid Mozilla model metadata"));return;}
        if(!QDir().mkpath(modelRoot())){fail(tr("Cannot create model directory"));return;}
        mozillaTemp=std::make_shared<QTemporaryDir>(modelRoot()+"/mozilla-XXXXXX");
        if(!mozillaTemp->isValid()){fail(tr("Cannot create model staging directory"));return;}
        mozillaItem=item;mozillaFiles=item.value("files").toList();mozillaIndex=0;mozillaDone=mozillaTotal=0;
        for(const auto &v:mozillaFiles)mozillaTotal+=v.toMap().value("size").toLongLong();
        nextMozillaFile();
    }
    void nextMozillaFile(){
        if(mozillaIndex>=mozillaFiles.size()){
            QString from=mozillaItem.value("from").toString(),to=mozillaItem.value("to").toString();
            QString path=mozillaTemp->path();
            const QString target=modelRoot()+"/"+from+"_"+to;
            const bool shared=QFileInfo::exists(path+"/vocab.spm");
            QString src=shared?"vocab.spm":"srcvocab.spm",trg=shared?"vocab.spm":"trgvocab.spm";
            QString config="relative-paths: true\nmodels: [model.intgemm.alphas.bin]\nvocabs: ["+src+", "+trg+"]\nshortlist: [lex.s2t.bin, false]\ngemm-precision: int8shiftAlphaAll\nbeam-size: 1\nworkspace: 128\nssplit-mode: paragraph\nmini-batch-words: 1024\nalignment: soft\n";
            QSaveFile cfg(path+"/config.intgemm8bitalpha.yml.bergamot.yml");
            QByteArray data=config.toUtf8();
            if(!cfg.open(QIODevice::WriteOnly)||cfg.write(data)!=data.size()||!cfg.commit()){fail(tr("Cannot write Mozilla configuration"));return;}
            QSaveFile meta(path+"/provenance.json");
            QByteArray metadata=QJsonDocument(QJsonObject::fromVariantMap(mozillaItem)).toJson();
            if(!meta.open(QIODevice::WriteOnly)||meta.write(metadata)!=metadata.size()||!meta.commit()){fail(tr("Cannot save Mozilla provenance"));return;}
            const auto attribution=ModelAttribution::create(
                QJsonObject::fromVariantMap(mozillaItem),
                from,to
            );

            if(!ModelAttribution::write(path,attribution)){
                fail(tr("Cannot save Mozilla attribution"));
                return;
            }

            if(QFileInfo::exists(target)||!QDir().rename(path,target)){fail(tr("Cannot publish Mozilla model"));return;}
            mozillaTemp->setAutoRemove(false);mozillaTemp.reset();
            ++generation;emit inventoryChanged();emit changed();next();return;
        }
        const auto f=mozillaFiles.at(mozillaIndex).toMap();
        const QString role=f.value("role").toString();
        const QString path=mozillaTemp->path();
        auto file=new QTemporaryFile(path+"/download-XXXXXX",this);
        if(!file->open()){file->deleteLater();fail(tr("Cannot create Mozilla download file"));return;}
        auto hash=std::make_shared<QCryptographicHash>(QCryptographicHash::Sha256);
        auto bad=std::make_shared<bool>(false);
        const qint64 size=f.value("size").toLongLong();
        auto reply=net.get(QNetworkRequest(QUrl(f.value("url").toString())));
        message=tr("Downloading Mozilla · %1 (%2/%3)").arg(role).arg(mozillaIndex+1).arg(mozillaFiles.size());emit changed();
        connect(reply,&QNetworkReply::readyRead,this,[file,hash,bad,reply,size]{
            QByteArray bytes=reply->readAll();
            if(file->size()+bytes.size()>size||file->write(bytes)!=bytes.size()){*bad=true;reply->abort();return;}hash->addData(bytes);
        });
        connect(reply,&QNetworkReply::downloadProgress,this,[this](qint64 done,qint64){
            received=mozillaDone+qMax(qint64(0),done);expected=mozillaTotal;fraction=expected>0?double(received)/expected:0;emit changed();
        });
        connect(reply,&QNetworkReply::finished,this,[this,file,hash,bad,reply,f,size,path,role]{
            QByteArray bytes=reply->readAll();
            if(file->size()+bytes.size()>size||file->write(bytes)!=bytes.size())*bad=true;
            hash->addData(bytes);
            bool ok=!*bad&&reply->error()==QNetworkReply::NoError&&reply->url().scheme()=="https"&&file->size()==size&&hash->result().toHex()==f.value("hash").toByteArray().toLower();
            reply->deleteLater();file->close();
            if(!ok){file->deleteLater();fail(tr("Mozilla compressed checksum or size mismatch"));return;}
            QString filename=role=="model"?"model.intgemm.alphas.bin":role=="lex"?"lex.s2t.bin":role+".spm";
            const QString compressed=file->fileName(),dest=path+"/"+filename;
            message=tr("Verifying Mozilla · %1").arg(role);emit changed();
            connect(&watcher,&QFutureWatcher<QString>::finished,this,[this,file,size]{
                QString error=watcher.result();watcher.disconnect(this);file->deleteLater();
                if(!error.isEmpty()){fail(error);return;}
                mozillaDone+=size;++mozillaIndex;nextMozillaFile();
            });
            watcher.setFuture(QtConcurrent::run([compressed,dest,f]{return decompressMozilla(compressed,dest,f.value("rawSize").toLongLong(),f.value("rawHash").toByteArray().toLower());}));
        });
    }
    void loadCatalogue(const QJsonArray &array){
        entries=array;QMap<QString,QString> names;
        for(auto v:entries){
            auto o=v.toObject();auto tags=o.value("srcTags").toObject();
            for(auto i=tags.begin();i!=tags.end();++i)if(!names.contains(i.key())||names.value(i.key()).isEmpty())names[i.key()]=i.value().toString();
            auto target=o.value("trgTag").toString();
            if(!target.isEmpty()&&(!names.contains(target)||names.value(target).isEmpty()))names[target]=o.value("trg").toString();
        }
        langs.clear();
        for(auto i=names.begin();i!=names.end();++i)langs.append(QVariantMap{{"code",i.key()},{"name",LanguageNames::display(i.key(),i.value())}});
        sortByName(langs);
    }
    qint64 received=0,expected=0;
    QQueue<QVariantMap> queue;
    QFutureWatcher<QString> watcher;
    double fraction=0;
    int generation=0;
    void fail(const QString &why){mozillaTemp.reset();queue.clear();loading=false;fraction=0;message=why;emit changed();}
    void next(){
        if(queue.isEmpty()){loading=false;fraction=1;message=tr("Available direct models installed");emit changed();return;}
        auto item=queue.dequeue();

        if(!permittedDownload(
            QJsonObject::fromVariantMap(item),
            item.value("from").toString(),
            item.value("to").toString())){
            fail(tr("Model is not approved for download"));
            return;
        }

        if(item.value("linguaRepository").toString()=="Mozilla"){startMozilla(item);return;}
        QString from=item.value("from").toString(),to=item.value("to").toString();

        qint64 approvedSize=-1;

#ifndef ACROSS_INTERNAL_DEVELOPMENT
        approvedSize=TranslationApproval::approvedArchiveSize(
            QJsonObject::fromVariantMap(item),
            from,to,
            TranslationApproval::approvedModels()
        );

        if(approvedSize<=0){
            fail(tr("Missing approved archive size"));
            return;
        }
#endif

        const qint64 maximumSize=
            approvedSize>0?approvedSize:536870912;

        received=0;expected=0;fraction=0;message=tr("Downloading %1 → %2 · %3").arg(from,to,item.value("linguaRepository").toString());emit changed();
        auto file=new QTemporaryFile(this);
        if(!file->open()){file->deleteLater();fail(tr("Cannot create download file"));return;}
        auto hash=std::make_shared<QCryptographicHash>(QCryptographicHash::Sha256);
        auto bad=std::make_shared<bool>(false);
        QNetworkRequest req{QUrl(item.value("url").toString())};
        req.setAttribute(QNetworkRequest::FollowRedirectsAttribute,true);
        auto reply=net.get(req);
        connect(reply,&QNetworkReply::readyRead,this,[file,hash,bad,reply,maximumSize]{
            QByteArray data=reply->readAll();
            if(file->size()+data.size()>maximumSize||file->write(data)!=data.size()){*bad=true;reply->abort();return;}
            hash->addData(data);
        });
        connect(reply,&QNetworkReply::downloadProgress,this,[this](qint64 done,qint64 total){received=done;expected=total;fraction=total>0?double(done)/total:0;emit changed();});
        connect(reply,&QNetworkReply::finished,this,[this,file,hash,bad,reply,item,from,to,maximumSize,approvedSize]{
            QByteArray tail=reply->readAll();
            if(file->size()+tail.size()>maximumSize||file->write(tail)!=tail.size())*bad=true;
            hash->addData(tail);
            bool ok=!*bad&&reply->error()==QNetworkReply::NoError&&reply->url().scheme()=="https"&&hash->result().toHex()==item.value("checksum").toByteArray().toLower()
                &&(approvedSize<0||file->size()==approvedSize);
            reply->deleteLater();
            file->close();
            if(!ok){file->deleteLater();fail(tr("Download failed or checksum mismatch"));return;}
            const auto attribution=ModelAttribution::create(
                QJsonObject::fromVariantMap(item),from,to
            );

            if(attribution.isEmpty()){
                file->deleteLater();
                fail(tr("Cannot establish model identity"));
                return;
            }

            message=tr("Installing %1 → %2").arg(from,to);emit changed();
            connect(&watcher,&QFutureWatcher<QString>::finished,this,[this,file]{
                QString error=watcher.result();
                watcher.disconnect(this);file->deleteLater();
                if(!error.isEmpty()){fail(error);return;}
                ++generation;emit inventoryChanged();emit changed();next();
            });
            QString path=file->fileName();
            watcher.setFuture(QtConcurrent::run(
                [path,from,to,attribution]{
                    return installArchive(
                        path,from,to,attribution
                    );
                }
            ));
        });
    }
    QNetworkAccessManager net;
    QJsonArray entries;
    QVariantList langs;
    bool loading=false;
    QString message=tr("Refresh catalogue to discover direct language models");
};
