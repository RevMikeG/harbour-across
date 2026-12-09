#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Integrate basic offline speech without bypassing neural model approvals."""
from pathlib import Path
import re
ROOT=Path(__file__).resolve().parents[1]
def change(s,old,new):
    if s.count(old)!=1: raise RuntimeError("Unexpected source anchor: "+old[:100])
    return s.replace(old,new,1)
tts=ROOT/"app/tts.h"
s=tts.read_text()
s=change(s,'#include <QDebug>','#include <QDebug>\n#include <QSet>\n#include <QStringList>')
s=s.replace('        rate=qBound(','''        // Discover languages from the exact bundled speech engine.
        QLibrary fallback("/usr/share/harbour-across/lib/libacross-espeak.so");
        if(fallback.load()) {
            typedef const char *(*ListFn)(const char *);
            const auto list=reinterpret_cast<ListFn>(fallback.resolve("across_espeak_languages"));
            const auto shutdown=reinterpret_cast<ControlFn>(fallback.resolve("across_espeak_shutdown"));
            if(list && shutdown) {
                const QByteArray data=fallbackData().toUtf8();
                const QStringList entries=QString::fromUtf8(list(data.constData())).split('\n');
                for(const auto &entry:entries) {
                    const QString lang=entry.trimmed().toLower();
                    if(!lang.isEmpty()) fallbackLanguages.insert(lang);
                }
                shutdown();
            }
            fallback.unload();
        }
        rate=qBound('''.replace("split('\n')","split('\\n')"),1)
s=change(s,'''        return voiceModels->supports(code);''','''        return voiceModels->supports(code) || fallbackSupports(code);''')
s=change(s,'''    Q_INVOKABLE void speak(''','''    Q_INVOKABLE bool fallbackSupports(const QString &code) const {
        return !fallbackLanguage(code).isEmpty();
    }

    Q_INVOKABLE bool ready(const QString &code) const {
        return voiceModels->ready(code) || fallbackSupports(code);
    }

    Q_INVOKABLE void speak(''')
start=s.index('        const QString root=voiceModels->activePath(language);')
end=s.index('        const QByteArray input=',start)
s=s[:start]+'''        const QString root=voiceModels->activePath(language);
        const bool neural=!root.isEmpty() && VoiceInstall::valid(root);
        const QString fallback= fallbackLanguage(language);
        if(!neural && fallback.isEmpty()) {
            setMessage("No voice installed for this language");
            return;
        }
        const QString engine=neural ? VoiceInstall::engine(root) : "espeak-basic";
        if(!loadEngine(engine))
            return;
        const QByteArray model=neural ? VoiceInstall::modelPath(root).toUtf8() : fallback.toUtf8();
        const QByteArray tokens=neural ? VoiceInstall::engineInputPath(root).toUtf8() : QByteArray();
        const QByteArray data=neural ? VoiceInstall::dataPath(root).toUtf8() : fallbackData().toUtf8();
        if(neural && (!QFileInfo::exists(QString::fromUtf8(model)) ||
            !QFileInfo::exists(QString::fromUtf8(tokens)))) {
            setMessage("Voice model is missing");
            return;
        }
        if(!QFileInfo(QString::fromUtf8(data)).isDir()) {
            setMessage("Voice data is missing");
            return;
        }
        qInfo() << "Across TTS engine:" << engine;

'''+s[end:]
s=change(s,'        setMessage("Generating speech offline...");','        setMessage(neural ? "Generating speech offline..." : "Generating basic speech offline...");')
s=change(s,'    bool loadEngine(const QString &engine) {','''    static QString fallbackData() {
        return QStringLiteral("/usr/share/harbour-across/espeak-fallback");
    }

    QString fallbackLanguage(QString code) const {
        code=code.toLower().replace('_','-');
        if(code=="zh" || code=="zh-cn" || code=="cmn") {
            if(fallbackLanguages.contains("cmn")) return "cmn";
        }
        if(code=="he" && fallbackLanguages.contains("he")) return "he";
        if(code=="no" && fallbackLanguages.contains("nb")) return "nb";
        if(fallbackLanguages.contains(code)) return code;
        const QString base=code.section('-',0,0);
        if(fallbackLanguages.contains(base)) return base;
        QStringList matches;
        for(const auto &lang:fallbackLanguages)
            if(lang.startsWith(base+"-")) matches.append(lang);
        matches.sort();
        return matches.isEmpty() ? QString() : matches.first();
    }

    bool loadEngine(const QString &engine) {''')
s=change(s,'        } else if(engine=="sherpa-onnx-vits") {','''        } else if(engine=="espeak-basic") {
            path="/usr/share/harbour-across/lib/libacross-espeak.so";
        } else if(engine=="sherpa-onnx-vits") {''')
# Clear / terminate fallback before library unload and when inventory changes.
s=change(s,'        loadedEngine=engine;','''        if(engine=="espeak-basic") {
            cacheClearFn=reinterpret_cast<ControlFn>(library.resolve("across_espeak_shutdown"));
            if(!cacheClearFn) {
                generateFn=nullptr; freeFn=nullptr; prepareFn=nullptr; cancelFn=nullptr;
                library.unload();
                setMessage("Basic speech engine interface is incomplete");
                return false;
            }
        }
        loadedEngine=engine;''')
s=change(s,'    QString loadedEngine;','    QSet<QString> fallbackLanguages;\n    QString loadedEngine;')
package=ROOT/"scripts/package-ui.sh"
p=package.read_text()
anchor='echo "PASS: Native Piper libraries and data verified"'
p=change(p,anchor,anchor+'''
# Reuse the same pinned PIC eSpeak static build used by Piper.
bash "$root/scripts/build-espeak-fallback.sh"
''')
anchor='    "$stage/$name/libacross-piper.so"'
p=change(p,anchor,anchor+'''
install -Dm755 "$root/.build/piper-aarch64-local/libacross-espeak.so" \\
    "$stage/$name/libacross-espeak.so"''')
spec=ROOT/"rpm/harbour-across-ui.spec"
r=spec.read_text()
r,n=re.subn(r'^Release:.*$', 'Release: 15.7',r,count=1,flags=re.M)
if n!=1: raise RuntimeError("Missing RPM release")
anchor='install -Dm755 libacross-piper.so %{buildroot}%{_datadir}/%{name}/lib/libacross-piper.so'
r=change(r,anchor,anchor+'\ninstall -Dm755 libacross-espeak.so %{buildroot}%{_datadir}/%{name}/lib/libacross-espeak.so')
anchor='cp -a qml licenses ocr-sha256.txt tts-voices.json tts-legacy-voices.json espeak-ng-data piper-espeak-ng-data %{buildroot}%{_datadir}/%{name}/'
r=change(r,anchor,anchor+'\nmkdir -p %{buildroot}%{_datadir}/%{name}/espeak-fallback\nln -s ../piper-espeak-ng-data %{buildroot}%{_datadir}/%{name}/espeak-fallback/espeak-ng-data')
changes={tts:s,package:p,spec:r}
# Speech controls should use the playback engine's capability, not only neural
# installation status. Leave the neural download manager itself unchanged.
for f in (ROOT/"qml").rglob("*.qml"):
    old=f.read_text()
    if f.name in ("VoiceModelsPage.qml","VoiceLicencePage.qml"):continue
    new=old.replace("voiceModels.ready(","tts.ready(")
    # Only replace capability checks in pages already using the speech object.
    if "tts.speak(" in old or "tts.ready(" in new:
        new=new.replace("voiceModels.supports(","tts.supports(")
    if new!=old:changes[f]=new
page=ROOT/"qml/pages/VoiceModelsPage.qml"
q=page.read_text()
anchor='            TextSwitch {'
if anchor not in q:raise RuntimeError("Voice page layout changed")
q=q.replace(anchor,'''            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                text: qsTr("Basic offline speech is built in for supported languages. Install a neural voice for more natural playback.")
            }
'''+anchor,1)
changes[page]=q
for f in changes:
    if f.with_suffix(f.suffix+".pre-espeak").exists():raise RuntimeError("Backup exists: "+str(f))
for f,content in changes.items():
    f.with_suffix(f.suffix+".pre-espeak").write_text(f.read_text())
    f.write_text(content)
    print("Updated:",f.relative_to(ROOT))
print("PASS: Basic speech integration; neural download approvals unchanged")
