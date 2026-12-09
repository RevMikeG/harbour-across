#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Record exact recognition identities; approval remains pending review."""
from pathlib import Path
import hashlib
import json
import re
import subprocess

ROOT=Path(__file__).resolve().parents[1]
E=ROOT/"licensing/evidence"
W=E/"whisper"
T=E/"tesseract"
SRC=ROOT/".build/ocr-checksums/source"
WR="5359861c739e955e79d9a303bcbc70fb988958b1"
OR="86098128c0b4f24f0e2aa2994de830614b474227"
TR="65727574dfcd264acbb0c3e07860e4e9e9b22185"

def require(ok,message):
    if not ok: raise SystemExit(message)

def git(*args):
    return subprocess.check_output(["git","-C",str(SRC),*args])

def sha(data):
    return hashlib.sha256(data).hexdigest()

def evidence(paths):
    return [{"path":str(p.relative_to(ROOT)),"sha256":sha(p.read_bytes())} for p in paths]

def main():
    require((W/"revision.txt").read_text().strip()==WR,"Whisper revision mismatch")
    require((W/"original-revision.txt").read_text().strip()==OR,"Original Whisper revision mismatch")
    require("Whisper's code and model weights are released under the MIT License" in (W/"OPENAI-README.md").read_text(),"Missing explicit Whisper weight licence")
    require("MIT License" in (W/"OPENAI-LICENSE").read_text(),"Missing MIT notice")
    require(re.search(r"^license:\s*mit\s*$",(W/"GGML-MODEL-CARD.md").read_text(),re.M),"Missing converted model licence")
    meta=json.loads((W/"ggml-metadata.json").read_text())
    require(meta["sha"]==WR and meta["id"]=="ggerganov/whisper.cpp" and meta["cardData"]["license"]=="mit","Whisper metadata mismatch")
    upstream={m["rfilename"]:m for m in meta["siblings"]}
    header=(ROOT/"app/speech-model-info.h").read_text()
    rows=re.findall(r'\{"([^"]+)",\s*"([^"]+)",\s*"([a-f0-9]{64})",\s*(\d+)LL\}',header)
    require(len(rows)==2 and {r[0] for r in rows}=={"tiny","base"},"Unexpected Whisper inventory")
    models=[]
    we=evidence([W/"revision.txt",W/"original-revision.txt",W/"OPENAI-README.md",W/"OPENAI-LICENSE",W/"GGML-MODEL-CARD.md",W/"ggml-metadata.json"])
    for id,name,h,size in rows:
        size=int(size)
        require(name=="ggml-"+id+"-q5_1.bin","Unexpected Whisper filename")
        m=upstream[name]
        require(m["size"]==size==m["lfs"]["size"] and m["lfs"]["sha256"]==h,"Whisper binary identity mismatch")
        models.append(dict(id=id,engine="whisper",filename=name,sha256=h,size=size,
            repository="ggerganov/whisper.cpp",revision=WR,
            url=f"https://huggingface.co/ggerganov/whisper.cpp/resolve/{WR}/{name}",
            license="MIT",provider="OpenAI / whisper.cpp",
            attribution="Whisper model weights: Copyright (c) 2022 OpenAI. Converted to GGML and quantised by the whisper.cpp project.",
            license_url=f"https://github.com/openai/whisper/blob/{OR}/LICENSE",
            evidence=we,upstream_identity_verified=True,binary_verified=False,approved=False))
        print("PASS: Whisper upstream identity",id,size,h)
    require((T/"source-revision.txt").read_text().strip()==TR,"Tesseract revision mismatch")
    require(git("rev-parse","HEAD").decode().strip()==TR,"OCR source checkout mismatch")
    for name in ("LICENSE","README.md"):
        require((T/name).read_bytes()==git("show",TR+":"+name),"OCR pinned evidence mismatch: "+name)
    require(re.search(r"All data in the repository are licensed under the\s+Apache-2.0 License",(T/"README.md").read_text()),"Explicit OCR data licence missing")
    require("Apache License" in (T/"LICENSE").read_text(),"Missing Apache notice")
    checks={}
    for line in (T/"sha256.txt").read_text().splitlines():
        h,name=line.split()
        require(re.fullmatch("[a-f0-9]{64}",h) and re.fullmatch("[a-z_]+\\.traineddata",name) and name not in checks,"Invalid OCR checksum row")
        checks[name]=h
    codes=re.findall(r'"([a-z_]+)\|[a-z]+\|[^"]+"',(ROOT/"app/ocr.h").read_text())
    require(len(codes)==49 and len(set(codes))==49 and set(checks)=={c+".traineddata" for c in codes},"OCR inventory mismatch")
    te=evidence([T/"source-revision.txt",T/"LICENSE",T/"README.md",T/"sha256.txt"])
    for code in sorted(codes):
        name=code+".traineddata"
        blob=git("show",TR+":"+name)
        h=sha(blob)
        require(h==checks[name] and 1024<len(blob)<=32*1024*1024,"OCR binary identity mismatch: "+name)
        models.append(dict(id=code,engine="tesseract",filename=name,sha256=h,size=len(blob),
            repository="tesseract-ocr/tessdata_fast",revision=TR,
            url=f"https://raw.githubusercontent.com/tesseract-ocr/tessdata_fast/{TR}/{name}",
            license="Apache-2.0",provider="Tesseract OCR / tessdata_fast",
            attribution="Tesseract tessdata_fast language model, distributed by the Tesseract OCR project under Apache-2.0.",
            license_url=f"https://github.com/tesseract-ocr/tessdata_fast/blob/{TR}/LICENSE",
            evidence=te,upstream_identity_verified=True,binary_verified=True,approved=False))
        print("PASS: OCR binary",code,len(blob),h)
    registry=dict(schema=1,application="Across",policy=dict(default_approval=False,distribution_method="direct-upstream",exact_identity_required=True,preserve_existing_installations=True),models=models)
    out=ROOT/"licensing/recognition-approvals.json"
    require(not out.exists(),"Registry already exists; refusing to overwrite review decisions")
    out.write_text(json.dumps(registry,indent=2)+"\n")
    print("Whisper identities:",len(rows))
    print("OCR verified binaries:",len(codes))
    print("Total identities:",len(models))
    print("Public approvals: 0 (review pending)")
    print("Registry:",out.relative_to(ROOT))

if __name__=="__main__":main()
