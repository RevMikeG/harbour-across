#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Validate recognition model evidence and generate the compiled registry."""
import argparse
import base64
import hashlib
import json
import re
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
REG=ROOT/"licensing/recognition-approvals.json"
OUT=ROOT/"app/recognitionallowlist.generated.h"
POLICY={
    "whisper":("MIT","ggerganov/whisper.cpp","5359861c739e955e79d9a303bcbc70fb988958b1",2),
    "tesseract":("Apache-2.0","tesseract-ocr/tessdata_fast","65727574dfcd264acbb0c3e07860e4e9e9b22185",49)
}

def require(ok,msg):
    if not ok:raise SystemExit(msg)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--approve-reviewed",action="store_true",
                   help="Record project approval of the reviewed exact direct-upstream identities")
    a=p.parse_args()
    d=json.loads(REG.read_text())
    require(d["schema"]==1 and d["application"]=="Across","Invalid registry")
    policy=d["policy"]
    require(policy["default_approval"] is False and policy["exact_identity_required"] is True and policy["distribution_method"]=="direct-upstream","Invalid approval policy")
    models=d["models"]
    require(len(models)==51,"Unexpected inventory")
    seen=set()
    counts={k:0 for k in POLICY}
    compiled=[]
    for m in models:
        engine=m["engine"];id=m["id"]
        require(engine in POLICY,"Unknown engine")
        lic,repo,rev,n=POLICY[engine]
        key=(engine,id)
        require(key not in seen,"Duplicate identity")
        seen.add(key);counts[engine]+=1
        require(m["license"]==lic and m["repository"]==repo and m["revision"]==rev,"Invalid provenance: "+id)
        if engine=="whisper":
            require(id in ("tiny","base"),"Unexpected speech model")
            filename="ggml-"+id+"-q5_1.bin"
            url=f"https://huggingface.co/{repo}/resolve/{rev}/{filename}"
            path=ROOT/".build/recognition-audit/whisper"/filename
            require(path.is_file(),"Missing verified Whisper binary")
            with path.open("rb") as f:
                digest=hashlib.file_digest(f,"sha256").hexdigest()
            require(path.stat().st_size==m["size"] and digest==m["sha256"],"Whisper binary mismatch")
        else:
            require(re.fullmatch("[a-z_]+",id),"Invalid OCR code")
            filename=id+".traineddata"
            url=f"https://raw.githubusercontent.com/{repo}/{rev}/{filename}"
            import subprocess
            blob=subprocess.check_output(["git","-C",str(ROOT/".build/ocr-checksums/source"),"show",rev+":"+filename])
            require(len(blob)==m["size"] and hashlib.sha256(blob).hexdigest()==m["sha256"],"OCR binary mismatch: "+id)
        require(m["filename"]==filename and m["url"]==url,"Invalid download identity")
        require(type(m["size"]) is int and m["size"]>1024 and re.fullmatch("[a-f0-9]{64}",m["sha256"]),"Invalid binary identity")
        require(m["binary_verified"] is True and m["upstream_identity_verified"] is True,"Missing verification")
        required=({"revision.txt","original-revision.txt","OPENAI-README.md","OPENAI-LICENSE","GGML-MODEL-CARD.md","ggml-metadata.json"} if engine=="whisper" else {"source-revision.txt","LICENSE","README.md","sha256.txt"})
        base=ROOT/"licensing/evidence"/engine
        names=set()
        for e in m["evidence"]:
            f=(ROOT/e["path"]).resolve()
            require(f.parent==base.resolve() and f.name in required and f.name not in names,"Invalid evidence path")
            names.add(f.name)
            require(hashlib.sha256(f.read_bytes()).hexdigest()==e["sha256"],"Evidence changed: "+str(f))
        require(names==required,"Incomplete evidence")
        if engine=="whisper":
            require("Whisper's code and model weights are released under the MIT License" in (base/"OPENAI-README.md").read_text(),"Missing weight licence")
            require(re.search(r"^license:\s*mit\s*$",(base/"GGML-MODEL-CARD.md").read_text(),re.M),"Missing GGML licence")
            require(m["license_url"]=="https://github.com/openai/whisper/blob/86098128c0b4f24f0e2aa2994de830614b474227/LICENSE","Incorrect licence URL")
        else:
            require(re.search(r"All data in the repository are licensed under the\s+Apache-2.0 License",(base/"README.md").read_text()),"Missing OCR data licence")
            require(m["license_url"]==f"https://github.com/{repo}/blob/{rev}/LICENSE","Incorrect licence URL")
        require(bool(m["provider"].strip()) and bool(m["attribution"].strip()),"Missing attribution")
        if a.approve_reviewed:
            m["approved"]=True
            m["approval_review"]={"distribution_method":"direct-upstream","licence_scope_reviewed":True,"attribution_reviewed":True,"exact_binary_verified":True}
        if m["approved"] is True:
            review=m.get("approval_review",{})
            require(review.get("distribution_method")=="direct-upstream" and all(review.get(k) is True for k in ("licence_scope_reviewed","attribution_reviewed","exact_binary_verified")),"Missing approval review")
            compiled.append({k:m[k] for k in ("engine","id","filename","sha256","size","repository","revision","url","license","provider","attribution","license_url")})
        print("PASS:",engine,id,"approved" if m["approved"] is True else "pending")
    require(all(counts[k]==POLICY[k][3] for k in POLICY),"Engine inventory mismatch")
    payload=base64.b64encode(json.dumps(compiled,separators=(",",":"),ensure_ascii=True).encode()).decode()
    chunks="\n".join('    "'+payload[i:i+100]+'"' for i in range(0,len(payload),100))
    header="// SPDX-License-Identifier: MPL-2.0\n// Generated by scripts/generate-recognition-allowlist.py\n#pragma once\nstatic const char recognitionAllowlistBase64[] =\n"+chunks+";\n"
    if a.approve_reviewed:
        tmp=REG.with_suffix(".tmp")
        tmp.write_text(json.dumps(d,indent=2)+"\n")
        tmp.replace(REG)
    OUT.write_text(header)
    print("Verified identities:",len(models))
    print("Compiled approvals:",len(compiled))
    print("Generated:",OUT.relative_to(ROOT))

if __name__=="__main__":main()
