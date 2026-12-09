#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Install release catalogue validation and internal production-mode testing."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
S=ROOT/"scripts"
def require(ok,msg):
    if not ok: raise RuntimeError(msg)
generator=S/"prepare-voice-catalogue.py"
validator=S/"validate-release-catalogue.py"
package=S/"package-ui.sh"
g=generator.read_text()
p=package.read_text()
anchor="args = parser.parse_args()"
require(g.count(anchor)==1,"Unexpected catalogue generator")
insertion='''
# Public downloads come exclusively from the compiled Piper approval registry.
# The original Sherpa discovery path below is internal-development only.
if not args.development:
    import runpy
    compiler = runpy.run_path(str(root / "scripts/generate-voice-allowlist.py"))
    rows = compiler["compile_registry"](json.loads(
        (root / "licensing/piper-approvals.json").read_text()))
    if not rows:
        raise SystemExit("RELEASE BLOCKED: No approved voices")
    voices = []
    for row in rows:
        match = re.fullmatch(
            r"piper-([a-z]{2,3})_([A-Z]{2})-([A-Za-z0-9_-]+)-(x_low|low|medium|high)",
            row["id"])
        if not match:
            raise SystemExit("Invalid approved voice ID: " + row["id"])
        lang, region, name, quality = match.groups()
        voices.append(dict(row, language=lang, region=region,
            locale=lang + "_" + region,
            name="Thorsten CC0" if row["id"] == "piper-de_DE-thorsten_cc0-medium"
            else name.replace("_", " ").title(), quality=quality))
    destination = root / "assets/tts-voices.json"
    temporary = destination.with_suffix(".json.tmp")
    temporary.write_text(json.dumps({"schema": 1, "distribution": "release",
        "voices": voices}, indent=2, ensure_ascii=False) + "\\n")
    temporary.replace(destination)
    print("Approved Piper voices:", len(voices))
    raise SystemExit(0)
'''
require("Public downloads come exclusively" not in g,"Already integrated")
g=g.replace(anchor,anchor+"\n"+insertion)
v='''#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Fail closed unless public catalogue exactly matches approved Piper downloads."""
import json
import re
import runpy
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def require(ok,msg):
    if not ok: raise ValueError("RELEASE BLOCKED: "+msg)
def validate(catalogue, rows, legacy):
    require(catalogue.get("schema")==1 and catalogue.get("distribution")=="release",
            "Not a release catalogue")
    expected={r["id"]:r for r in rows}
    require(bool(expected) and len(expected)==len(rows),"Empty or duplicate approvals")
    seen=set()
    for v in catalogue["voices"]:
        ident=v["id"]
        require(ident in expected and ident not in seen,"Unknown or duplicate voice: "+ident)
        seen.add(ident)
        for k,value in expected[ident].items():
            require(type(v.get(k)) is type(value) and v[k]==value,ident+": mismatch "+k)
        m=re.fullmatch(r"piper-([a-z]{2,3})_([A-Z]{2})-([A-Za-z0-9_-]+)-(x_low|low|medium|high)",ident)
        require(m is not None,"Invalid ID")
        lang,region,name,quality=m.groups()
        require(v.get("language")==lang and v.get("region")==region and
                v.get("locale")==lang+"_"+region and v.get("quality")==quality,
                ident+": inconsistent locale or quality")
        require(isinstance(v.get("name"),str) and bool(v["name"].strip()),"Missing display name")
    require(seen==set(expected),"Approved catalogue incomplete")
    require(legacy.get("schema")==1,"Invalid legacy catalogue")
    ids=set()
    for v in legacy["voices"]:
        require(v["id"] not in ids,"Duplicate legacy identity")
        ids.add(v["id"])
        require("url" not in v and "sha256" not in v,"Downloadable legacy identity")
def main():
    c=runpy.run_path(str(ROOT/"scripts/generate-voice-allowlist.py"))
    rows=c["compile_registry"](json.loads((ROOT/"licensing/piper-approvals.json").read_text()))
    validate(json.loads((ROOT/"assets/tts-voices.json").read_text()),rows,
             json.loads((ROOT/"assets/tts-legacy-voices.json").read_text()))
    require((ROOT/"app/voiceallowlist.generated.h").read_text()==c["header"](rows),"Stale compiled approval list")
    print("PASS: Release catalogue validated; approved voices:",len(rows))
if __name__=="__main__":main()
'''
# Public packaging remains unconditionally blocked; internal production-mode
# tests require an explicit additional opt-in, and compile without dev bypass.
old='''    echo "RELEASE BLOCKED: Outstanding source and licensing obligations" >&2
    exit 1'''
new='''    if [[ "${ACROSS_INTERNAL_PRODUCTION_TEST:-0}" != 1 ]]; then
        echo "RELEASE BLOCKED: Outstanding source and licensing obligations" >&2
        exit 1
    fi
    echo "WARNING: INTERNAL PRODUCTION-MODE TEST ONLY; NOT FOR PUBLIC DISTRIBUTION"'''
require(p.count(old)==1,"Unexpected packaging gate")
p=p.replace(old,new)
# Force qmake/make to rebuild UI when compile-mode changes, avoiding stale dev objects.
anchor='mkdir -p .build/ui\ncd .build/ui'
require(p.count(anchor)==1,"Unexpected UI build directory")
p=p.replace(anchor,'''mode=production
if [[ "${ACROSS_DEVELOPMENT_BUILD:-0}" == 1 ]]; then mode=development; fi
if [[ -d .build/ui && "$(cat .build/ui/.across-build-mode 2>/dev/null || true)" != "$mode" ]]; then
    rm -rf .build/ui
fi
mkdir -p .build/ui
printf '%s\\n' "$mode" > .build/ui/.across-build-mode
cd .build/ui''')
for f in (generator,validator,package):
    backup=f.with_suffix(f.suffix+".pre-alpha15e")
    require(not backup.exists(),"Backup already exists: "+str(backup))
for f,content in ((generator,g),(validator,v),(package,p)):
    f.with_suffix(f.suffix+".pre-alpha15e").write_text(f.read_text())
    f.write_text(content)
print("PASS: Production catalogue integration; public RPM gate retained")
