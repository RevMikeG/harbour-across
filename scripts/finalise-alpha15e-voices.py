#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Publish reviewed Thorsten bytes explicitly; keep public RPM gate intact."""
import argparse
import hashlib
import json
import runpy
import subprocess
import tempfile
import re
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
ID="piper-de_DE-thorsten_cc0-medium"
REPO="RevMikeG/lingua-models"
TAG="piper-voices-v1"
OUT=ROOT/".build/piper-final-distribution"
REG=ROOT/"licensing/piper-approvals.json"
E=ROOT/"licensing/evidence/voices/multilingual-creators/thorsten"
SHA="dfd036d9c7079f9aaac393b9247ad3d57eda23c0cc09c778204380522ba8babe"
MODEL="3fb6d89734bba7b995e398955722a1aae8ccd237bf64ed67f5256f79300fb62f"
CONFIG="d5909431612ff35daa899ed89c26fffa0de037a64559a9e4aecd80c7fddb9c41"
REV="9beb8542b91ec176ad58adbf9f6085f96b6caa17"
def require(ok,msg):
    if not ok: raise RuntimeError(msg)
def run(*args):
    subprocess.run(args,cwd=ROOT,check=True)
def output(*args):
    return subprocess.check_output(args,cwd=ROOT,text=True)
def digest(p):
    with p.open("rb") as f: return hashlib.file_digest(f,"sha256").hexdigest()
def write(p,obj):
    tmp=p.with_suffix(p.suffix+".tmp")
    tmp.write_text(json.dumps(obj,indent=2,ensure_ascii=False)+"\n")
    tmp.replace(p)
def compiler():
    return runpy.run_path(str(ROOT/"scripts/generate-voice-allowlist.py"))
def catalogue(rows):
    result=[]
    for row in rows:
        m=re.fullmatch(r"piper-([a-z]{2,3})_([A-Z]{2})-([A-Za-z0-9_-]+)-(x_low|low|medium|high)",row["id"])
        require(m is not None,"Invalid approved catalogue ID")
        lang,region,name,quality=m.groups()
        result.append(dict(row,language=lang,region=region,locale=lang+"_"+region,
                           name="Thorsten CC0" if row["id"]==ID else name.replace("_"," ").title(),
                           quality=quality))
    require(result,"No approved voices")
    return {"schema":1,"distribution":"release","voices":result}
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--publish",action="store_true",required=True)
    p.add_argument("--confirm-native-tested",action="store_true",required=True)
    p.parse_args()
    a=OUT/(ID+".tar.bz2")
    report=json.loads((OUT/"thorsten-final-identity.json").read_text())
    require(report["sha256"]==SHA and digest(a)==SHA and a.stat().st_size==59898788,"Final archive mismatch")
    require(report["model_sha256"]==MODEL and report["config_sha256"]==CONFIG and report["source_revision"]==REV,"Final identity mismatch")
    require(report["license"]=="CC0-1.0","Wrong licence")
    for name,sha in report["evidence_sha256"].items():
        require(Path(name).name==name and digest(E/name)==sha,"Evidence mismatch: "+name)
    require(len(report["evidence_sha256"])==11,"Incomplete evidence")
    require(json.loads(output("gh","api","repos/"+REPO))["private"] is False,"Model repository must be public")
    registry=json.loads(REG.read_text())
    v=next(v for v in registry["voices"] if v["id"]==ID)
    require(v["creator_source"]["model_sha256"]==MODEL and v["creator_source"]["config_sha256"]==CONFIG,"Registry mismatch")
    require(v["licensing"]["model_license"]=="CC0-1.0","Registry licence mismatch")
    url="https://github.com/"+REPO+"/releases/download/"+TAG+"/"+a.name
    v["verification"].update({k:True for k in ("basic_identity_recorded","model_license_reviewed","training_provenance_reviewed","base_model_reviewed","attribution_reviewed","device_tested","archive_verified")})
    v["licensing"]["base_model_license"]="CC0-1.0"
    v["distribution"].update(approved=True,archive_sha256=SHA,archive_size=a.stat().st_size,url=url,model_sha256=MODEL,config_sha256=CONFIG,source_revision=REV,
        rights_review=dict(commercial_use_permitted=True,redistribution_permitted=True,modification_permitted=True,exact_model_and_config_licence_reviewed=True,
            evidence=[str((E/n).relative_to(ROOT)) for n in sorted(report["evidence_sha256"])]))
    v["distribution_review_note"]="Creator declarations and pinned ancestry reviewed; training not independently reproduced. Native candidate model and configuration synthesis passed; final archive installer validated."
    c=compiler()
    rows=c["compile_registry"](registry)
    cat=catalogue(rows)
    require(len(rows)==1 and rows[0]["id"]==ID,"Unexpected additional approval")
    active=ROOT/"assets/tts-voices.json"
    legacy=ROOT/"assets/tts-legacy-voices.json"
    old=json.loads(active.read_text())
    leg=json.loads(legacy.read_text())
    retained={x["id"]:x for x in leg["voices"]}
    for x in old["voices"]:
        retained.setdefault(x["id"],{k:y for k,y in x.items() if k not in ("url","sha256")})
    for x in registry["voices"]:
        if not x.get("distribution_candidate") and not x.get("development_archive"): continue
        ident=x["id"]
        m=re.fullmatch(r"piper-([a-z]{2,3})_([A-Z]{2})-([A-Za-z0-9_-]+)-(x_low|low|medium|high)",ident)
        if not m: continue
        lang,region,name,quality=m.groups()
        retained.setdefault(ident,dict(id=ident,language=lang,region=region,locale=lang+"_"+region,name=name.replace("_"," ").title(),quality=quality,size=x.get("distribution_candidate",x.get("development_archive",{})).get("size",0)))
    leg["voices"]=list(retained.values())
    # Do not overwrite remote assets. Retry safely if an earlier upload succeeded.
    probe=subprocess.run(["gh","release","view",TAG,"--repo",REPO,"--json","assets,isDraft"],cwd=ROOT,capture_output=True,text=True)
    if probe.returncode:
        run("gh","release","create",TAG,"--repo",REPO,"--title","Across Piper voices v1","--notes","Thorsten CC0 by Thorsten Müller. Original model and configuration; CC0 legal text and provenance included.","--draft")
        state={"assets":[],"isDraft":True}
    else:
        state=json.loads(probe.stdout)
    if not any(x["name"]==a.name for x in state["assets"]):
        run("gh","release","upload",TAG,str(a),"--repo",REPO)
    with tempfile.TemporaryDirectory() as tmp:
        run("gh","release","download",TAG,"--repo",REPO,"--pattern",a.name,"--dir",tmp)
        require(digest(Path(tmp)/a.name)==SHA,"Remote asset mismatch")
    if state["isDraft"]:
        run("gh","release","edit",TAG,"--repo",REPO,"--draft=false")
    with tempfile.TemporaryDirectory() as tmp:
        target=Path(tmp)/a.name
        run("curl","-fL","--retry","2",url,"-o",str(target))
        require(digest(target)==SHA and target.stat().st_size==a.stat().st_size,"Public bytes mismatch")
    write(REG,registry)
    write(legacy,leg)
    write(active,cat)
    run("python3","scripts/generate-voice-allowlist.py")
    run("python3","scripts/generate-voice-identities.py")
    print("PASS: Published and independently downloaded exact Thorsten archive")
    print("PASS: One approved public voice; legacy entries retained")
    print("Public RPM release remains blocked")
if __name__=="__main__":main()
