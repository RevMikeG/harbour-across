#include "speech.h"
#include <sailfishapp.h>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDataStream>
#include <QUrl>
#include <QDebug>
#include <QTimer>
#include <QSettings>
#include <QtConcurrent/QtConcurrentRun>
#ifdef LINGUA_BUNDLED_PICO
#include "picoapi.h"
#include <vector>
#endif

namespace {
struct Voice { const char *locale; const char *signal; };
const Voice voices[] = {
    {"en-GB", "en-GB_kh0_sg.bin"}, {"en-US", "en-US_lh0_sg.bin"},
    {"de-DE", "de-DE_gl0_sg.bin"}, {"fr-FR", "fr-FR_nk0_sg.bin"},
    {"es-ES", "es-ES_zl0_sg.bin"}, {"it-IT", "it-IT_cm0_sg.bin"}
};
Voice chooseVoice(QString lang)
{
    lang = lang.toLower().replace(QLatin1Char('_'), QLatin1Char('-'));
    if (lang == QLatin1String("en-us")) return voices[1];
    const QString base = lang.section(QLatin1Char('-'), 0, 0);
    for (const Voice &v : voices)
        if (QString::fromLatin1(v.locale).left(2) == base) return v;
    return voices[0];
}

#ifdef LINGUA_BUNDLED_PICO
// Each request owns its memory and handles. Only the single synthesis worker
// calls the Pico API; audio and all QML interactions stay on the GUI thread.
struct PicoSession {
    std::vector<unsigned char> memory = std::vector<unsigned char>(2500000);
    pico_System system = nullptr;
    pico_Engine engine = nullptr;
    pico_Resource ta = nullptr, sg = nullptr;
    bool defined = false;
    static const pico_Char *name() { return reinterpret_cast<const pico_Char *>("LinguaVoice"); }
    ~PicoSession() {
        if (engine) pico_disposeEngine(system, &engine);
        if (defined) pico_releaseVoiceDefinition(system, name());
        if (sg) pico_unloadResource(system, &sg);
        if (ta) pico_unloadResource(system, &ta);
        if (system) pico_terminate(&system);
    }
};
#endif

QByteArray synthesize(const QString &directory, const QString &text, const QString &language)
{
#ifdef LINGUA_BUNDLED_PICO
    const Voice v = chooseVoice(language);
    const QDir dir(directory);
    const QByteArray taPath = QFile::encodeName(dir.filePath(QString::fromLatin1(v.locale) + QStringLiteral("_ta.bin")));
    const QByteArray sgPath = QFile::encodeName(dir.filePath(QString::fromLatin1(v.signal)));
    PicoSession p;
    pico_Retstring taName = {}, sgName = {};
    if (pico_initialize(p.memory.data(), pico_Uint32(p.memory.size()), &p.system) != 0 ||
        pico_loadResource(p.system, reinterpret_cast<const pico_Char *>(taPath.constData()), &p.ta) != 0 ||
        pico_loadResource(p.system, reinterpret_cast<const pico_Char *>(sgPath.constData()), &p.sg) != 0 ||
        pico_getResourceName(p.system, p.ta, taName) != 0 ||
        pico_getResourceName(p.system, p.sg, sgName) != 0 ||
        pico_createVoiceDefinition(p.system, PicoSession::name()) != 0) {
        qWarning("Lingua speech: Pico voice initialization failed");
        return {};
    }
    p.defined = true;
    if (pico_addResourceToVoiceDefinition(p.system, PicoSession::name(), reinterpret_cast<const pico_Char *>(taName)) != 0 ||
        pico_addResourceToVoiceDefinition(p.system, PicoSession::name(), reinterpret_cast<const pico_Char *>(sgName)) != 0 ||
        pico_newEngine(p.system, PicoSession::name(), &p.engine) != 0) {
        qWarning("Lingua speech: Pico engine initialization failed");
        return {};
    }
    QByteArray input = text.toUtf8();
    input.append('\0');
    QByteArray pcm;
    int offset = 0;
    int iterations = 0;
    while (offset < input.size()) {
        pico_Int16 sent = 0;
        if (pico_putTextUtf8(p.engine, reinterpret_cast<const pico_Char *>(input.constData() + offset),
                            pico_Int16(qMin(8192,input.size() - offset)), &sent) != 0 || sent < 0 ||
                            sent > input.size() - offset) return {};
        offset += sent;
        pico_Status status;
        do {
            short buffer[128];
            pico_Int16 received = 0, type = 0;
            status = pico_getData(p.engine, buffer, sizeof(buffer), &received, &type);
            if (status != PICO_STEP_BUSY && status != PICO_STEP_IDLE) return {};
            if (received < 0 || received > int(sizeof(buffer)) || (received % 2)) return {};
            if (received) {
                // Sailfish ARM targets are little endian; Pico emits signed 16-bit PCM.
                pcm.append(reinterpret_cast<const char *>(buffer), received);
            }
            // Bound resource consumption even if the synthesizer fails to make progress.
            if (++iterations > 200000 || pcm.size() > 16000 * 2 * 120) return {};
        } while (status == PICO_STEP_BUSY);
        if (!sent && status == PICO_STEP_IDLE) return {};
    }
    return pcm;
#else
    Q_UNUSED(directory)
    Q_UNUSED(text)
    Q_UNUSED(language)
    return {};
#endif
}

bool writeWave(const QString &path, const QByteArray &pcm)
{
    if (pcm.isEmpty()) return false;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    QDataStream out(&file);
    out.setByteOrder(QDataStream::LittleEndian);
    out.writeRawData("RIFF", 4);
    out << quint32(36 + pcm.size());
    out.writeRawData("WAVEfmt ", 8);
    out << quint32(16) << quint16(1) << quint16(1) << quint32(16000)
        << quint32(32000) << quint16(2) << quint16(16);
    out.writeRawData("data", 4);
    out << quint32(pcm.size());
    return out.writeRawData(pcm.constData(), pcm.size()) == pcm.size() && out.status() == QDataStream::Ok;
}
}


Speech::Speech(QObject *parent):QObject(parent){
    directory=SailfishApp::pathTo(QStringLiteral("assets/picotts/voices")).toLocalFile();
    player.setVolume(1.0);
    connect(&worker,&QFutureWatcher<QByteArray>::finished,this,&Speech::completed);
    connect(&player,&QSoundEffect::playingChanged,this,[this]{
        if(player.isPlaying()){started=true;emit changed();}
        else if(started){started=false;QTimer::singleShot(0,this,[this]{if(!player.isPlaying()&&playing)finish();});}
    });
    connect(&player,&QSoundEffect::statusChanged,this,[this]{
        if(playing&&player.status()==QSoundEffect::Error){message=tr("Audio playback failed");finish();}
    });
}
Speech::~Speech(){stop();worker.waitForFinished();}
bool Speech::supported(QString language)const{
    QString base=language.toLower().section('-',0,0);
    if(base!="en"&&base!="de"&&base!="fr"&&base!="es"&&base!="it")return false;
    Voice v=chooseVoice(language);
    QDir dir(directory);
    return temp.isValid()&&QFileInfo(dir.filePath(QString::fromLatin1(v.locale)+"_ta.bin")).isReadable()&&QFileInfo(dir.filePath(QString::fromLatin1(v.signal))).isReadable();
}
QString Speech::englishVoice()const{return QSettings().value("speech/englishVoice","en-GB").toString();}
void Speech::setEnglishVoice(QString value){if(value!="en-GB"&&value!="en-US")return;QSettings().setValue("speech/englishVoice",value);emit changed();}
void Speech::say(QString text,QString language,QString part){
    if(busy())return;
    message.clear();
    if(language=="en")language=englishVoice();
    if(!supported(language)){message=tr("No offline voice for this language");emit changed();return;}
    text=text.trimmed();
    if(text.isEmpty())return;
    if(text.size()>2000){message=tr("Speech currently supports up to 2,000 characters at a time");emit changed();return;}
    // Plain text, not Pico markup.
    text.replace("&"," and ").replace("<"," ").replace(">"," ");
    section=part; generating=true; cancelled=false;emit changed();
    const QString dir=directory;
    worker.setFuture(QtConcurrent::run([dir,text,language]{return synthesize(dir,text,language);}));
}
void Speech::completed(){
    generating=false;
    auto pcm=worker.result();
    if(cancelled){section.clear();emit changed();return;}
    if(pcm.isEmpty()){message=tr("Could not generate speech. Try a shorter passage.");section.clear();emit changed();return;}
    path=temp.path()+"/speech-"+QString::number(++serial)+".wav";
    if(!writeWave(path,pcm)){message=tr("Could not prepare audio");finish();return;}
    playing=true;started=false;
    player.setSource(QUrl::fromLocalFile(path));
    if(playing)player.play();
    emit changed();
}
void Speech::finish(){
    playing=false;started=false;
    player.stop();player.setSource(QUrl());
    if(!path.isEmpty()){QFile::remove(path);path.clear();}
    section.clear();emit changed();
}
void Speech::stop(){cancelled=true;finish();}
