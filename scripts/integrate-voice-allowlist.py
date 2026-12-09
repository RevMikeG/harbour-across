#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
def edit(path, changes):
    p = ROOT / path
    text = p.read_text()
    for old, new in changes:
        if text.count(old) != 1:
            raise SystemExit("Unexpected source in " + path + ": " + old[:100])
        text = text.replace(old, new, 1)
    return p, text

manager = edit("app/voicemodels.h", [
    ('#include "voiceinstall.h"', '#include "voiceinstall.h"\n#include "voiceapproval.h"'),
    ('''                if(voice.value("sha256").toString().size()!=64)
                    continue;

                if(voice.value("size").toLongLong()<=0)
                    continue;

                voices.append(voice);''',
     '''                if(!VoiceApproval::permitted(voice)) {
                    // Preserve known installed voices, never their download URL.
                    voice.remove("url");
                    voice.remove("sha256");
                    voice["legacyOnly"]=true;
                    legacyVoices.append(voice);
                    continue;
                }

                voices.append(voice);'''),
    ('''            if(voice.value("id").toString()==id)
                return voice;

        }

        return QVariantMap();'''.replace("return voice;\n\n", "return voice;\n"),
     '''            if(voice.value("id").toString()==id
               && VoiceApproval::permitted(voice))
                return voice;
        }

        return QVariantMap();''') if False else
    ('''    QVariantMap downloadInfo(const QString &id) const {
        for(const QVariant &entry:voices) {
            const QVariantMap voice=entry.toMap();

            if(voice.value("id").toString()==id)
                return voice;''',
     '''    QVariantMap downloadInfo(const QString &id) const {
        for(const QVariant &entry:voices) {
            const QVariantMap voice=entry.toMap();

            if(voice.value("id").toString()==id
               && VoiceApproval::permitted(voice))
                return voice;'''),
    ('''                legacyVoices.append(voice);
            }
        }

        timeout''',
     '''                bool known=false;
                for(const QVariant &entry:legacyVoices) {
                    if(entry.toMap().value("id").toString()==id) {
                        known=true;
                        break;
                    }
                }
                if(!known)
                    legacyVoices.append(voice);
            }
        }

        timeout''')
])
package = edit("scripts/package-ui.sh", [
    ('python3 "$root/scripts/generate-translation-allowlist.py"',
     'python3 "$root/scripts/generate-voice-allowlist.py"\npython3 "$root/scripts/generate-translation-allowlist.py"')
])
for p, text in (manager, package):
    p.write_text(text)
    print("PASS: Integrated", p.relative_to(ROOT))
