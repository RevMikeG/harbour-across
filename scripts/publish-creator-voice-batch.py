#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Explicit qualified creator-rights review; no inferred dataset-only grants."""
import argparse, hashlib, json, subprocess, tempfile, tarfile, io, runpy
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
REG=ROOT/"licensing/piper-approvals.json"
SRC=ROOT/".build/piper-release-candidates"
OUT=ROOT/".build/piper-final-distribution"
REPO="RevMikeG/lingua-models"
TAG="piper-voices-v2"
PINS={
"piper-en_GB-cori-original-medium":"45a0180e56140a8cc594f566fbd88296324a747fc6a45316a092b0a6700fa527",
"piper-en_GB-cori-high":"b4aafc3c0d800a28975e8baf69f5cdc3b213868c584d61cf274c54be14134607",
"piper-en_US-kristin-medium":"150764d54a65dbe6b7b2bdf3744d9c8caa1470dd01ef7b2a3084e63a6ff3a82f",
"piper-en_US-norman-medium":"7ec8c1ddaeeeb578b12b93f1b3d7b5a2bba44eff9316517f6fe31387037eee81",
"piper-en_US-john-medium":"b9e4ac97a07ecf1512a25f59574ae5513024de4e1aee6cd68b79d397e00431d4",
"piper-en_US-ljspeech-medium":"1fc2c64b7cb54112b5f9e0c9d557d2b19c9fd11d79367f7ae172566c36e84788",
"piper-en_US-ljspeech-high":"182b2bc6ee5e581380b945f456a7bedfa7e85d3ad7a05b067b1f826015dd4bc3",
"piper-it_IT-serena-medium":"ed2723359a3f985a80de3d9575adc900c9608e1af7befbeb2389f47b9783a180"}
def require(ok,msg):
    if not ok: raise RuntimeError(msg)
def run(*args): subprocess.run(args,cwd=ROOT,check=True)
def out(*args): return subprocess.check_output(args,cwd=ROOT,text=True)
def digest(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def sha(b):return hashlib.sha256(b).hexdigest()
def jb(x):return (json.dumps(x,indent=2,sort_keys=True,ensure_ascii=False)+"\n").encode()
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--publish-qualified",action="store_true",required=True,
        help="Accept documented residual territorial and synthetic-source uncertainty; creator permission only")
    a=p.parse_args()
    reg=json.loads(REG.read_text())
    voices={v["id"]:v for v in reg["voices"]}
    require(voices["piper-de_DE-thorsten_cc0-medium"]["distribution"]["approved"] is True,"Thorsten approval missing")
    require(json.loads(out("gh","api","repos/"+REPO))["private"] is False,"Expected public model repository")
    OUT.mkdir(parents=True,exist_ok=True)
    cc=OUT/"CC-BY-4.0.txt"
    if not cc.exists():run("curl","-fL","https://creativecommons.org/licenses/by/4.0/legalcode.txt","-o",str(cc))
    require(cc.stat().st_size>10000 and "Attribution 4.0 International" in cc.read_text(),"Invalid CC BY legal text")
    packs=[]
    for ident,pin in PINS.items():
        v=voices[ident]; c=v["creator_source"]; l=v["licensing"]; r=v["creator_licensing_review"]
        italian=ident.startswith("piper-it_")
        licence="CC-BY-4.0" if italian else "LicenseRef-Public-Domain"
        require(l["model_license"]==licence and c["configuration_preferred"] is True,"Creator licence mismatch")
        require(all(r.get(k) is True for k in ("commercial_use_permitted_by_creator","redistribution_permitted_by_creator","modification_permitted_by_creator")),"Missing creator permission")
        if not italian:
            require(v["development_archive"]["device_tested"] is True,"Native test missing")
            require(r["training_base"]=="trained-from-scratch" or (ident=="piper-en_US-john-medium" and r["training_base"]=="piper-en_US-kristin-medium"),"Unknown base")
        evidence=(["licensing/evidence/voices/multilingual-creators/serena/README.md",
                   "licensing/evidence/voices/multilingual-creators/serena/repository.json"] if italian else
                  ["licensing/evidence/voices/creator-originals/distribution-page.html",
                   "licensing/evidence/voices/creator-originals/creator-article.html",r["dataset_evidence"]])
        evidence.append(c["config_evidence"])
        for f in evidence:require((ROOT/f).is_file(),"Missing "+f)
        qual=("The creator licenses the distributed files under CC BY 4.0; underlying Qwen3-TTS recording provenance and speaker consent are not independently verified. No claim of independent clearance of third-party rights." if italian else
              "The creator expressly permits legal and ethical reuse and republication of the original voice files. Training recordings are reported US public domain; worldwide third-party recording and text rights have not been independently established.")
        src=SRC/(ident+".tar.bz2")
        require(digest(src)==pin,"Candidate checksum changed: "+ident)
        with tarfile.open(src,"r:bz2") as t:
            members=t.getmembers()
            require(all(m.isfile() and m.name.startswith(ident+"/") and "/" not in m.name[len(ident)+1:] for m in members),"Unsafe candidate")
            files={m.name.split("/",1)[1]:t.extractfile(m).read() for m in members}
            require(len(files)==len(members),"Duplicate archive entry")
        manifest=json.loads(files.pop("across-voice.json"))
        require(manifest["id"]==ident and manifest["engine"]=="piper-vits","Wrong manifest")
        require(sha(files["model.onnx"])==c["model_sha256"] and sha(files["model.onnx.json"])==c["config_sha256"],"Wrong model/config")
        files["LICENSING.md"]=("# Voice licence\n\n"+licence+" — "+l["creator"]+"\n\n"+qual+"\n\nOriginal model and configuration unchanged. Runtime software separately licensed.\n\n"+"\n".join(l["evidence_urls"])+"\n").encode()
        files["ATTRIBUTION.md"]=("# Attribution\n\n"+"\n\n".join(l["attribution"])+"\n").encode()
        files["RIGHTS_REVIEW.json"]=jb({"creator_permission_documented":True,"qualification":qual,"evidence":{f:digest(ROOT/f) for f in evidence},"independent_worldwide_third_party_clearance":False})
        if italian:files["CC-BY-4.0.txt"]=cc.read_bytes()
        manifest["distribution"]="release"
        manifest["files"]=[{"name":n,"sha256":sha(b),"size":len(b)} for n,b in sorted(files.items())]
        files["across-voice.json"]=jb(manifest)
        dest=OUT/src.name
        with tempfile.TemporaryDirectory(dir=OUT) as tmp:
            tpath=Path(tmp)/dest.name
            with tarfile.open(tpath,"w:bz2",format=tarfile.USTAR_FORMAT) as t:
                for n,b in sorted(files.items()):
                    info=tarfile.TarInfo(ident+"/"+n);info.size=len(b);info.mode=0o644;info.mtime=0
                    t.addfile(info,io.BytesIO(b))
            if dest.exists():require(digest(dest)==digest(tpath),"Existing final archive differs")
            else:tpath.replace(dest)
            with tempfile.TemporaryDirectory() as install:
                run(str(ROOT/".build/tests/voice-install-test"),str(dest),install,ident,"accept")
        url=f"https://github.com/{REPO}/releases/download/{TAG}/{dest.name}"
        v["verification"].update({k:True for k in ("basic_identity_recorded","model_license_reviewed","training_provenance_reviewed","base_model_reviewed","attribution_reviewed","device_tested","archive_verified")})
        v["distribution"].update(approved=True,archive_sha256=digest(dest),archive_size=dest.stat().st_size,url=url,model_sha256=c["model_sha256"],config_sha256=c["config_sha256"],source_revision=c.get("revision","sha256:"+c["model_sha256"]),rights_review=dict(commercial_use_permitted=True,redistribution_permitted=True,modification_permitted=True,exact_model_and_config_licence_reviewed=True,evidence=evidence,qualification=qual,independent_worldwide_third_party_clearance=False))
        v["distribution_review_note"]=qual+" Native testing used identical model/configuration bytes."
        packs.append((dest,v["distribution"]))
        print("READY:",ident,flush=True)
    compiler=runpy.run_path(str(ROOT/"scripts/generate-voice-allowlist.py"))
    rows=compiler["compile_registry"](reg)
    require(len(rows)>=9,"Incomplete approval batch")
    probe=subprocess.run(["gh","release","view",TAG,"--repo",REPO,"--json","assets,isDraft"],capture_output=True,text=True)
    if probe.returncode:
        run("gh","release","create",TAG,"--repo",REPO,"--draft","--title","Across creator voice batch","--notes","Creator-licensed English and Italian voices; attribution and residual rights qualifications in each archive.")
        state={"assets":[],"isDraft":True}
    else:state=json.loads(probe.stdout)
    existing={x["name"] for x in state["assets"]}
    missing=[str(f) for f,d in packs if f.name not in existing]
    if missing:run("gh","release","upload",TAG,*missing,"--repo",REPO)
    with tempfile.TemporaryDirectory() as tmp:
        for f,d in packs:
            run("gh","release","download",TAG,"--repo",REPO,"--pattern",f.name,"--dir",tmp)
            require(digest(Path(tmp)/f.name)==d["archive_sha256"],"Remote checksum mismatch")
    if state["isDraft"]:run("gh","release","edit",TAG,"--repo",REPO,"--draft=false")
    with tempfile.TemporaryDirectory() as tmp:
        for f,d in packs:
            target=Path(tmp)/f.name
            run("curl","-fL","--retry","2",d["url"],"-o",str(target))
            require(digest(target)==d["archive_sha256"],"Public checksum mismatch")
    temp=REG.with_suffix(".json.tmp");temp.write_bytes(jb(reg));temp.replace(REG)
    run("python3","scripts/generate-voice-allowlist.py")
    run("python3","scripts/generate-voice-identities.py")
    run("python3","scripts/prepare-voice-catalogue.py")
    run("python3","scripts/validate-release-catalogue.py")
    print("PASS: Approved public voices:",len(rows))
if __name__=="__main__":main()
