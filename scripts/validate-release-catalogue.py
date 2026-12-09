#!/usr/bin/env python3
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
