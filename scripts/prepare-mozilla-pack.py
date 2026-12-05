#!/usr/bin/env python3
"""Host-only, checksum-verified Mozilla Remote Settings pack preparation."""
import argparse
import gzip
import hashlib
import json
import re
import subprocess
import tarfile
import tempfile
import urllib.request
from pathlib import Path
from urllib.parse import urljoin, urlparse

SERVER = "https://firefox.settings.services.mozilla.com/v1"
RECORDS = SERVER + "/buckets/main/collections/translations-models-v2/records"
HASH = re.compile(r"^[a-fA-F0-9]{64}$")
LIMIT = 512 * 1024 * 1024

def json_get(url):
    with urllib.request.urlopen(url, timeout=45) as response:
        if urlparse(response.geturl()).scheme != "https":
            raise ValueError("Insecure redirect")
        data = response.read(16 * 1024 * 1024 + 1)
        next_page = response.headers.get("Next-Page")
    if len(data) > 16 * 1024 * 1024:
        raise ValueError("Registry response too large")
    return json.loads(data), next_page

def registry():
    info, _ = json_get(SERVER + "/")
    base = info["capabilities"]["attachments"]["base_url"]
    if urlparse(base).scheme != "https":
        raise ValueError("Insecure attachment base")
    records, url, seen = [], RECORDS, set()
    while url:
        if url in seen or len(seen) >= 100:
            raise ValueError("Registry pagination loop")
        seen.add(url)
        if not url.startswith(RECORDS):
            raise ValueError("Unexpected pagination URL")
        doc, next_page = json_get(url)
        records.extend(doc["data"])
        url = urljoin(url, next_page) if next_page else None
    return base, records

def groups(records):
    result = {}
    for row in records:
        a = row.get("attachment", {})
        src, trg = row.get("sourceLanguage", ""), row.get("targetLanguage", "")
        version, arch, role = row.get("version", ""), row.get("architecture", ""), row.get("fileType", "")
        if not all(isinstance(x, str) for x in (src,trg,version,arch,role)):
            continue
        if not all(re.fullmatch("[a-zA-Z0-9-]{2,16}", x) for x in (src,trg)) or src == trg:
            continue
        if not re.fullmatch(r"[0-9]+(?:\.[0-9]+)*", version):
            continue
        if arch not in {"tiny", "base"} or role not in {"model","lex","vocab","srcvocab","trgvocab"}:
            continue
        if not HASH.fullmatch(str(a.get("hash",""))) or not HASH.fullmatch(str(row.get("decompressedHash",""))):
            continue
        if not all(isinstance(n,int) and 0<n<=LIMIT for n in (a.get("size"),row.get("decompressedSize"))):
            continue
        key = src,trg,version,arch
        slots = result.setdefault(key,{})
        if role in slots:
            slots[role] = None  # ambiguous version, never mix attachments
        else:
            slots[role] = row
    return {k:v for k,v in result.items() if all(v.values()) and
            set(v) in ({"model","lex","vocab"},{"model","lex","srcvocab","trgvocab"})}

def checked_download(url, path, size, expected):
    h = hashlib.sha256()
    total = 0
    with urllib.request.urlopen(url, timeout=90) as response, path.open("xb") as f:
        if urlparse(response.geturl()).scheme != "https":
            raise ValueError("Insecure attachment redirect")
        while True:
            chunk = response.read(1024*1024)
            if not chunk: break
            total += len(chunk)
            if total > size: raise ValueError("Compressed size exceeded")
            h.update(chunk); f.write(chunk)
    if total != size or h.hexdigest() != expected.lower():
        raise ValueError("Compressed attachment verification failed")

def decompress(source, dest, size, expected):
    h = hashlib.sha256()
    total = 0
    with subprocess.Popen(["zstd","-d","-c","--",str(source)],stdout=subprocess.PIPE) as proc:
        try:
            with dest.open("xb") as f:
                while True:
                    chunk=proc.stdout.read(1024*1024)
                    if not chunk: break
                    total+=len(chunk)
                    if total>size: raise ValueError("Decompressed size exceeded")
                    h.update(chunk); f.write(chunk)
            if proc.wait()!=0: raise ValueError("Zstandard decompression failed")
        finally:
            if proc.poll() is None: proc.kill()
    if total!=size or h.hexdigest()!=expected.lower():
        raise ValueError("Decompressed attachment verification failed")

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--list",action="store_true")
    p.add_argument("--from-code")
    p.add_argument("--to-code")
    p.add_argument("--version")
    p.add_argument("--architecture",choices=["tiny","base"],default="tiny")
    p.add_argument("--out",type=Path)
    p.add_argument("--precision",choices=["int8shiftAll","int8shiftAlphaAll"])
    a=p.parse_args()
    base, records=registry()
    complete=groups(records)
    if a.list:
        for src,trg,version,arch in sorted(complete):
            print(src,trg,version,arch)
        print(f"{len(complete)} complete versioned groups; not native compatibility claims")
        return
    key=(a.from_code,a.to_code,a.version,a.architecture)
    if key not in complete or not a.out or not a.precision:
        p.error("Choose an exact complete group from --list, output and reviewed precision")
    slots=complete[key]
    a.out.mkdir(parents=True,exist_ok=True)
    pair=a.from_code+"_"+a.to_code
    output=a.out/(pair+".mozilla.experimental.tar.gz")
    if output.exists(): p.error("Output exists")
    names={"model":"model.intgemm.alphas.bin" if a.precision=="int8shiftAlphaAll" else "model.intgemm8.bin",
           "lex":"lex.s2t.bin","vocab":"vocab.spm","srcvocab":"srcvocab.spm","trgvocab":"trgvocab.spm"}
    with tempfile.TemporaryDirectory(prefix="lingua-mozilla-") as tmp:
        root=Path(tmp); pack=root/pair; pack.mkdir()
        for role,row in slots.items():
            att=row["attachment"]
            location=att["location"]
            if not isinstance(location,str) or location.startswith("/") or ":" in location or ".." in location.split("/"):
                raise ValueError("Unsafe attachment location")
            url=urljoin(base.rstrip("/")+"/",location)
            compressed=root/(role+".zst")
            print("Verifying",role,flush=True)
            checked_download(url,compressed,att["size"],att["hash"])
            decompress(compressed,pack/names[role],row["decompressedSize"],row["decompressedHash"])
        src=trg="vocab.spm"
        if "vocab" not in slots: src,trg="srcvocab.spm","trgvocab.spm"
        (pack/"config.intgemm8bitalpha.yml").write_text(
            f"relative-paths: true\nmodels: [{names['model']}]\nvocabs: [{src}, {trg}]\n"
            f"shortlist: [lex.s2t.bin, false]\ngemm-precision: {a.precision}\n"
            "beam-size: 1\nworkspace: 128\nssplit-mode: paragraph\nmini-batch-words: 1024\nalignment: soft\n")
        (pack/"provenance.json").write_text(json.dumps({"registry":RECORDS,"records":slots,
            "native_validation":"pending","licence_review":"pending","precision":a.precision},indent=2))
        with tarfile.open(output,"x:gz") as tar:
            tar.add(pack,arcname=pair)
    print(output)
    print("Experimental only: validate exact precision, engine compatibility and licence before publication.")

if __name__=="__main__":
    main()
