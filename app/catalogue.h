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
#include <QDirIterator>
#include <QSettings>
#include <QLocale>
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
public:
    explicit Catalogue(QObject *parent=nullptr):QObject(parent){
        QFile cache(modelRoot()+"/catalogue.json");
        if(cache.open(QIODevice::ReadOnly)&&cache.size()<8388608) {
            auto array=QJsonDocument::fromJson(cache.readAll()).object().value("models").toArray();
            if(!array.isEmpty()){
                for(auto v:array){
                    auto o=v.toObject();
                    QString repo=o.value("linguaRepository").toString("TranslateLocally");
                    if(repo!="TranslateLocally"&&repo!="OPUS-MT"&&repo!="HPLT")continue;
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
        return QSettings("uk.thegreens","Lingua").value("languages/"+key,fallback).toString();
    }
    Q_INVOKABLE void saveLanguages(QString from,QString to){
        QSettings s("uk.thegreens","Lingua");s.setValue("languages/from",from);s.setValue("languages/to",to);
    }
    Q_INVOKABLE QString languageName(QString code)const {
        for(const auto &item:langs){auto m=item.toMap();if(m.value("code").toString()==code)return m.value("name").toString();}
        if(code=="en")return tr("English");if(code=="de")return tr("German");if(code=="fr")return tr("French");
        QLocale locale(code);QString name=QLocale::languageToString(locale.language());
        return locale.language()==QLocale::C?code:name;
    }
    QVariantList installedPacks()const{
        QVariantList result;
        QStringList seen;
        const QString legacy=QDir::homePath()+"/.local/share/harbour-lingua/models";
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
                result.append(QVariantMap{{"from",from},{"to",to},{"name",languageName(from)+" → "+languageName(to)},{"size",QString::number(bytes/1048576.0,'f',1)+" MiB"},{"bytes",QVariant::fromValue(bytes)},{"managed",true},{"legacy",!match.hasMatch()||root!=modelRoot()}});
            }
        }
        return result;
    }
    QVariantList installedLanguages()const{
        QMap<QString,QString> names;
        for(const auto &v:installedPacks()){
            auto m=v.toMap();for(const QString &key: {QString("from"),QString("to")}){
                QString code=m.value(key).toString();names[code]=languageName(code);
            }
        }
        QVariantList result;
        for(auto i=names.begin();i!=names.end();++i)result.append(QVariantMap{{"code",i.key()},{"name",i.value()}});
        return result;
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
        const QStringList roots={modelRoot(),QDir::homePath()+"/.local/share/harbour-lingua/models"};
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
        pendingRepos=3;
        message=tr("Fetching TranslateLocally, OPUS-MT and HPLT catalogues…");emit changed();
        fetchRepository("TranslateLocally","https://translatelocally.com/models.json");
        fetchRepository("OPUS-MT","https://object.pouta.csc.fi/OPUS-MT-models/app/models.json");
        fetchRepository("HPLT","https://raw.githubusercontent.com/hplt-project/bitextor-mt-models/refs/heads/main/models.json");
    }
    Q_INVOKABLE QVariantMap find(QString from,QString to)const{
        if(from==to)return {};
        QJsonObject best;
        for(auto v:entries){
            auto o=v.toObject();
            if(!o.value("srcTags").toObject().contains(from)||o.value("trgTag").toString()!=to)continue;
            if(QUrl(o.value("url").toString()).scheme()!="https" || !QRegularExpression("^[a-fA-F0-9]{64}$").match(o.value("checksum").toString()).hasMatch())continue;
            const bool tiny=o.value("type").toString().contains("tiny",Qt::CaseInsensitive);
            const bool bestTiny=best.value("type").toString().contains("tiny",Qt::CaseInsensitive);
            if(best.isEmpty()||(!bestTiny&&tiny))best=o;
        }
        return best.toVariantMap();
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
    Q_INVOKABLE bool installed(QString from,QString to) const {
        if(!validCode(from)||!validCode(to))return false;
        const QString cfg="/config.intgemm8bitalpha.yml.bergamot.yml";
        return QFileInfo::exists(modelRoot()+"/"+from+"_"+to+cfg)
            || QFileInfo::exists(modelRoot()+"/"+from+to+cfg)
            || QFileInfo::exists(modelRoot()+"/"+from+to+".student.tiny11"+cfg)
            || QFileInfo::exists(QDir::homePath()+"/.local/share/harbour-lingua/models/"+from+"_"+to+cfg)
            || QFileInfo::exists(QDir::homePath()+"/.local/share/harbour-lingua/models/"+from+to+cfg)
            || QFileInfo::exists(QDir::homePath()+"/.local/share/harbour-lingua/models/"+from+to+".student.tiny11"+cfg);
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
        QJsonObject tags=o.value("srcTags").toObject();
        QString target=o.value("trgTag").toString();
        // Older OPUS entries encode ISO 639-3 source and target in shortName.
        if(repo=="OPUS-MT"){
            auto m=QRegularExpression("^([a-z]{3})-([a-z]{3})-").match(o.value("shortName").toString());
            if(m.hasMatch()){
                if(tags.isEmpty())tags.insert(m.captured(1),o.value("src"));
                if(target.isEmpty())target=m.captured(2);
            }
        }
        QJsonObject normalized;
        for(auto i=tags.begin();i!=tags.end();++i){
            const QString key=normalizeCode(i.key());
            if(validCode(key))normalized.insert(key,i.value());
        }
        // Correct an upstream HPLT catalogue typo without changing the language code.
        if(repo=="HPLT"&&normalized.contains("gl"))normalized["gl"]="Galician";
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
        const QStringList order={"TranslateLocally","OPUS-MT","HPLT"};
        for(const QString &repo:order){
            for(auto v:repositories.value(repo)){
                auto o=normalizeEntry(v.toObject(),repo);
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
        for(auto i=names.begin();i!=names.end();++i)langs.append(QVariantMap{{"code",i.key()},{"name",i.value().isEmpty()?i.key():i.value()}});
    }
    qint64 received=0,expected=0;
    QQueue<QVariantMap> queue;
    QFutureWatcher<QString> watcher;
    double fraction=0;
    int generation=0;
    void fail(const QString &why){queue.clear();loading=false;fraction=0;message=why;emit changed();}
    void next(){
        if(queue.isEmpty()){loading=false;fraction=1;message=tr("Available direct models installed");emit changed();return;}
        auto item=queue.dequeue();
        QString from=item.value("from").toString(),to=item.value("to").toString();
        received=0;expected=0;fraction=0;message=tr("Downloading %1 → %2 · %3").arg(from,to,item.value("linguaRepository").toString());emit changed();
        auto file=new QTemporaryFile(this);
        if(!file->open()){file->deleteLater();fail(tr("Cannot create download file"));return;}
        auto hash=std::make_shared<QCryptographicHash>(QCryptographicHash::Sha256);
        auto bad=std::make_shared<bool>(false);
        QNetworkRequest req{QUrl(item.value("url").toString())};
        req.setAttribute(QNetworkRequest::FollowRedirectsAttribute,true);
        auto reply=net.get(req);
        connect(reply,&QNetworkReply::readyRead,this,[file,hash,bad,reply]{
            QByteArray data=reply->readAll();
            if(file->size()+data.size()>536870912||file->write(data)!=data.size()){*bad=true;reply->abort();return;}
            hash->addData(data);
        });
        connect(reply,&QNetworkReply::downloadProgress,this,[this](qint64 done,qint64 total){received=done;expected=total;fraction=total>0?double(done)/total:0;emit changed();});
        connect(reply,&QNetworkReply::finished,this,[this,file,hash,bad,reply,item,from,to]{
            QByteArray tail=reply->readAll();
            if(file->size()+tail.size()>536870912||file->write(tail)!=tail.size())*bad=true;
            hash->addData(tail);
            bool ok=!*bad&&reply->error()==QNetworkReply::NoError&&reply->url().scheme()=="https"&&hash->result().toHex()==item.value("checksum").toByteArray().toLower();
            reply->deleteLater();
            file->close();
            if(!ok){file->deleteLater();fail(tr("Download failed or checksum mismatch"));return;}
            message=tr("Installing %1 → %2").arg(from,to);emit changed();
            connect(&watcher,&QFutureWatcher<QString>::finished,this,[this,file]{
                QString error=watcher.result();
                watcher.disconnect(this);file->deleteLater();
                if(!error.isEmpty()){fail(error);return;}
                ++generation;emit inventoryChanged();emit changed();next();
            });
            QString path=file->fileName();
            watcher.setFuture(QtConcurrent::run([path,from,to]{return installArchive(path,from,to);}));
        });
    }
    QNetworkAccessManager net;
    QJsonArray entries;
    QVariantList langs;
    bool loading=false;
    QString message=tr("Refresh catalogue to discover direct language models");
};
