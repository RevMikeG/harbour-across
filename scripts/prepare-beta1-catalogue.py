#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Restrict Beta 1 downloads to the documented CC0 voice; retain local identities."""
import json
import subprocess
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def read(p):return (ROOT/p).read_text()
def write(p,d):
    f=ROOT/p
    tmp=f.with_suffix(f.suffix+".tmp")
    tmp.write_text(json.dumps(d,indent=2,ensure_ascii=False)+"\n")
    tmp.replace(f)
regpath="licensing/piper-approvals.json"
activepath="assets/tts-voices.json"
legacypath="assets/tts-legacy-voices.json"
reg=json.loads(read(regpath))
active=json.loads(read(activepath))
legacy=json.loads(read(legacypath))
keep="piper-de_DE-thorsten_cc0-medium"
approved=[v for v in reg["voices"] if v.get("distribution",{}).get("approved") is True]
assert any(v["id"]==keep for v in approved)
held={v["id"] for v in approved if v["id"]!=keep}
assert held <= {v["id"] for v in active["voices"]}
for v in approved:
    if v["id"] in held:
        v["distribution"]["approved"]=False
        v["distribution"]["release_hold"]="Beta 1: unresolved underlying third-party rights; retain historical evidence"
        if "creator_licensing_review" in v:
            v["creator_licensing_review"]["public_distribution_approved"]=False
legacy_map={v["id"]:v for v in legacy["voices"]}
assert len(legacy_map)==len(legacy["voices"])
for v in active["voices"]:
    if v["id"] in held:
        row={k:val for k,val in v.items() if k not in ("url","sha256")}
        row["legacyOnly"]=True
        legacy_map[v["id"]]=row
legacy["voices"]=list(legacy_map.values())
write(regpath,reg)
write(legacypath,legacy)
for script in ("prepare-voice-catalogue.py","generate-voice-allowlist.py","generate-voice-identities.py","validate-release-catalogue.py"):
    subprocess.run([sys.executable,str(ROOT/"scripts"/script)],check=True)
assert [v["id"] for v in json.loads(read(activepath))["voices"]]==[keep]
print("Held public downloads:",len(held))
print("PASS: Thorsten download retained; legacy identities retained; public binary gate unchanged")
