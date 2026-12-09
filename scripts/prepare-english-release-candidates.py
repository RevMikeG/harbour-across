#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Private candidates only; never grants distribution approval."""
import argparse
import json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
BUILDER=ROOT/"scripts/prepare-piper-voice-pack.py"
IDS=("piper-en_GB-cori-original-medium","piper-en_GB-cori-high",
     "piper-en_US-kristin-medium","piper-en_US-norman-medium",
     "piper-en_US-john-medium","piper-en_US-ljspeech-medium",
     "piper-en_US-ljspeech-high")
def require(ok,msg):
    if not ok: raise ValueError(msg)
source=BUILDER.read_text()
def replace(old,new):
    global source
    require(source.count(old)==1,"Unexpected builder source: "+old[:80])
    source=source.replace(old,new,1)
replace("    # Preserve the pinned upstream model card when applicable.",
        "    documents.update(candidate_documents(voice, source))\n    # Preserve the pinned upstream model card when applicable.")
require(source.count('"distribution": "development"')==3,"Unexpected distribution fields")
source=source.replace('"distribution": "development"','"distribution": "candidate"')
ns={"__name__":"english_candidate_builder","__file__":str(BUILDER)}
exec(compile(source,str(BUILDER),"exec"),ns)
ns["OUTPUT"]=ROOT/".build/piper-release-candidates"
registry=json.loads(ns["REGISTRY"].read_text())
voices={v["id"]:v for v in registry["voices"]}
def candidate_documents(v,source):
    c=v["creator_source"]
    l=v["licensing"]
    r=v["creator_licensing_review"]
    ident=v["id"]
    require(v["distribution"]["approved"] is False,ident+": already approved")
    require(c["configuration_preferred"] is True and source["type"]=="creator-original",ident+": original source required")
    require(l["model_license"]=="LicenseRef-Public-Domain",ident+": creator declaration missing")
    require(all(r.get(k) is True for k in ("commercial_use_permitted_by_creator","redistribution_permitted_by_creator","modification_permitted_by_creator")),ident+": creator permission incomplete")
    require(v["development_archive"]["device_tested"] is True,ident+": prior native test missing")
    base=r["training_base"]
    require(base=="trained-from-scratch" or (ident=="piper-en_US-john-medium" and base=="piper-en_US-kristin-medium"),ident+": unresolved base")
    if base!="trained-from-scratch":
        require(voices[base]["creator_licensing_review"]["training_base"]=="trained-from-scratch","Unresolved parent")
    evidence=ROOT/r["dataset_evidence"]
    require(evidence.is_file() and evidence.stat().st_size>0,"Missing dataset evidence")
    e=ROOT/"licensing/evidence/voices/creator-originals"
    evidence_hashes={str(p.relative_to(ROOT)):ns["sha256"](p) for p in
        (e/"distribution-page.html",e/"creator-article.html",evidence)}
    provenance=dict(source,training_base=base,dataset_evidence_sha256=evidence_hashes,
                    public_distribution_approved=False)
    notice=("# Voice licensing review\n\n"+ident+"\n\n"
        "Private candidate. Public redistribution has not been approved.\n\n"
        "The creator declares the model public domain and permits reuse, redistribution and modification. "
        "The original creator model and configuration are included unchanged. "
        "Final configuration redistribution and applicable third-party rights remain under review.\n\n"
        "Dataset evidence concerns US public-domain status; worldwide rights are not confirmed.\n\n"
        "Training base: "+base+"\n\nEvidence:\n"+
        "\n".join("- "+u for u in l["evidence_urls"])+"\n")
    return {"LICENSING.md":notice.encode(),
            "ATTRIBUTION.md":("# Attribution\n\n"+"\n\n".join(l["attribution"])+"\n").encode(),
            "PROVENANCE.json":ns["json_bytes"](provenance),
            "RIGHTS_REVIEW.json":ns["json_bytes"]({"creator_review":r,"public_distribution_approved":False,
                "model_license":l["model_license"],"dataset_license":l["dataset_license"]})}
ns["candidate_documents"]=candidate_documents
def main():
    p=argparse.ArgumentParser()
    p.add_argument("voices",nargs="*",choices=None)
    args=p.parse_args()
    selected=args.voices or IDS
    require(all(i in IDS for i in selected),"Only seven reviewed English candidates supported")
    results=[]
    for i in dict.fromkeys(selected):
        v=voices[i]
        # Preflight notices before invoking compression.
        candidate_documents(v,{"type":"creator-original"})
        c=v["creator_source"]
        name=ns["CREATOR_MODELS"][i]
        ns["verify"](ROOT/".build/voice-audit/creator-originals"/(name+".onnx.json"),c["config_sha256"])
        result=ns["build"](v)
        require(result["approved"] is False and result["distribution"]=="candidate","Unexpected approval")
        results.append(result)
    dest=ns["OUTPUT"]/"english-candidate-identities.json"
    dest.write_bytes(ns["json_bytes"]({"schema":1,"voices":results,"approved":False}))
    print("Private English candidates:",len(results))
    print("Public approvals granted: 0")
if __name__=="__main__":
    main()
