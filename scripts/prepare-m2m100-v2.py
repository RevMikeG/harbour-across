#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Build a private distribution candidate from the audited v1/v2 files."""
import gzip
import hashlib
import io
import json
import re
import subprocess
import tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EVIDENCE = ROOT / "licensing/evidence/m2m100"
WORK = ROOT / ".build/model-release-audit/m2m100"
SOURCE = WORK / "v2/m2m100-418m-int8"
DEST = WORK / "v2-final"
REV = "55c2e61bbf05dfb8d7abccdc3fae6fc8512fd636"
PREFIX = "m2m100-418m-int8/"

def digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()

def info(path):
    return {"sha256": digest(path), "bytes": path.stat().st_size}

def encode(obj):
    return (json.dumps(obj, indent=2, sort_keys=True, ensure_ascii=False)+"\n").encode()

def main():
    license_rev = (EVIDENCE / "fairseq-license-revision.txt").read_text().strip()
    assert re.fullmatch("[a-f0-9]{40}", license_rev)
    conversion_rev = subprocess.check_output(
        ["git", "rev-parse", "1376947"], cwd=ROOT, text=True).strip()
    original = EVIDENCE / "manifest.json"
    model = json.loads(original.read_text())
    assert model["revision"] == REV and model["source"] == "facebook/m2m100_418M"
    assert model["license"] == "MIT" and model["engine_version"] == "4.6.0"
    assert model["quantization"] == "int8" and len(set(model["languages"])) == 100
    assert digest(original) == "3323a305163ef80d54b8575a87692f444e2feaf510fc78859e958774b4c11c9d"
    assert digest(EVIDENCE/"LICENSE-M2M100") == "52412d7bc7ce4157ea628bbaacb8829e0a9cb3c58f57f99176126bc8cf2bfc85"
    assert digest(EVIDENCE/"UPSTREAM-MODEL-CARD.md") == "1fd660f130aedc5ecf1796b47ab47d43d3c4b36541f5387b7adb3df75cb5dfdb"
    assert re.search(r"^license:\s*mit\s*$",(EVIDENCE/"UPSTREAM-MODEL-CARD.md").read_text(),re.M|re.I)
    expected_runtime = {"model.bin","config.json","shared_vocabulary.json",
        "tokenizer/added_tokens.json","tokenizer/sentencepiece.bpe.model",
        "tokenizer/special_tokens_map.json","tokenizer/tokenizer_config.json","tokenizer/vocab.json"}
    assert set(model["files"]) == expected_runtime
    paths = {name: SOURCE/name for name in model["files"]}
    for name,path in paths.items():
        assert path.is_file() and not path.is_symlink() and info(path)==model["files"][name],name
        print("PASS:",name,flush=True)
    paths.update({"lingua-experimental.json":original,
        "LICENSE-M2M100":EVIDENCE/"LICENSE-M2M100",
        "UPSTREAM-MODEL-CARD.md":EVIDENCE/"UPSTREAM-MODEL-CARD.md"})
    attribution = (
        "# M2M-100 418M INT8 - Across model pack\n\n"
        "Original model: Facebook AI / Meta AI.\n\n"
        "Copyright (c) Facebook, Inc. and its affiliates.\n\n"
        f"Upstream: https://huggingface.co/facebook/m2m100_418M/tree/{REV}\n\n"
        "Model card declares MIT. The matching Fairseq MIT notice is included.\n"
        f"Licence evidence: https://github.com/facebookresearch/fairseq/blob/{license_rev}/LICENSE\n\n"
        "Converted by Mike Green using CTranslate2 4.6.0, INT8.\n"
        f"Historical conversion script: https://github.com/RevMikeG/harbour-across/blob/{conversion_rev}/scripts/prepare-m2m100.py\n\n"
        "The v2 package preserves the original converted weights, tokenizer and runtime files.\n"
        "The historical conversion manifest is unchanged. Exact conversion environment reproducibility has not been established.\n"
        "Translation quality varies by language.\n"
    ).encode()
    manifest = {
        "schema": 2, "id":"m2m100-418m-int8-v2",
        "source":model["source"],"revision":REV,"license":"MIT",
        "engine":"ctranslate2","engine_version":"4.6.0","quantization":"int8",
        "languages":model["languages"],"conversion_script_revision":conversion_rev,
        "fairseq_license_revision":license_rev,
        "files":{name:info(path) for name,path in paths.items()}
    }
    manifest["files"]["ATTRIBUTION.md"]={"sha256":hashlib.sha256(attribution).hexdigest(),"bytes":len(attribution)}
    docs={"ATTRIBUTION.md":attribution,"manifest.json":encode(manifest)}
    DEST.mkdir(parents=True,exist_ok=True)
    archive=DEST/"m2m100-418m-int8.tar.gz"
    temporary=DEST/"candidate.tmp"
    try:
        with temporary.open("wb") as raw:
            with gzip.GzipFile(filename="",mode="wb",fileobj=raw,mtime=0,compresslevel=6) as gz:
                with tarfile.open(fileobj=gz,mode="w|",format=tarfile.USTAR_FORMAT) as tar:
                    for name in sorted(set(paths)|set(docs)):
                        entry=tarfile.TarInfo(PREFIX+name)
                        entry.mode=0o644
                        if name in docs:
                            payload=docs[name];entry.size=len(payload)
                            tar.addfile(entry,io.BytesIO(payload))
                        else:
                            entry.size=paths[name].stat().st_size
                            with paths[name].open("rb") as f:tar.addfile(entry,f)
        seen=set()
        with tarfile.open(temporary,"r|gz") as tar:
            for member in tar:
                assert member.isfile() and member.name.startswith(PREFIX)
                name=member.name[len(PREFIX):]
                assert name not in seen
                seen.add(name)
                with tar.extractfile(member) as f:
                    actual=hashlib.file_digest(f,"sha256").hexdigest()
                expected=manifest["files"].get(name)
                if name=="manifest.json":
                    expected={"sha256":hashlib.sha256(docs[name]).hexdigest(),"bytes":len(docs[name])}
                assert expected and actual==expected["sha256"] and member.size==expected["bytes"],name
        assert seen==set(manifest["files"])|{"manifest.json"}
        if archive.exists():
            assert info(archive)==info(temporary),"Existing final candidate differs; refusing overwrite"
        else:temporary.replace(archive)
    finally:temporary.unlink(missing_ok=True)
    identity={"schema":1,"id":manifest["id"],"archive":info(archive),
        "manifest_sha256":hashlib.sha256(docs["manifest.json"]).hexdigest(),
        "distribution_manifest":manifest,"public_release_approved":False}
    (DEST/"candidate-identity.json").write_bytes(encode(identity))
    (DEST/"manifest.json").write_bytes(docs["manifest.json"])
    (DEST/"ATTRIBUTION.md").write_bytes(attribution)
    (DEST/(archive.name+".sha256")).write_text(digest(archive)+"  "+archive.name+"\n")
    print("Verified runtime files:",len(expected_runtime))
    print("Verified package entries:",len(seen))
    print("Archive bytes:",archive.stat().st_size)
    print("Archive SHA256:",identity["archive"]["sha256"])
    print("Manifest SHA256:",identity["manifest_sha256"])
    print("Candidate:",archive)
    print("Public release approved: false")

if __name__=="__main__":main()
