#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .build/ocr-checksums
python3 - <<'PY'
import pathlib,re,subprocess,hashlib
root=pathlib.Path(".build/ocr-checksums")
url="https://github.com/tesseract-ocr/tessdata_fast.git"
repo=root/"source"
if not repo.exists():
    subprocess.run(["git","clone","--depth","1","--branch","4.1.0",url,str(repo)],check=True)
subprocess.run(["git","-C",str(repo),"diff","--exit-code","HEAD"],check=True)
assert subprocess.check_output(["git","-C",str(repo),"rev-parse","HEAD"]).strip()==subprocess.check_output(["git","-C",str(repo),"rev-parse","4.1.0^{commit}"]).strip()
codes=re.findall(r'"([a-z_]+)\|[a-z]+\|[^"]+"',pathlib.Path("app/ocr.h").read_text())
assert codes and len(codes)==len(set(codes))
lines=[]
for code in sorted(codes):
    filename=code+".traineddata"
    blob=subprocess.check_output(["git","-C",str(repo),"show","HEAD:"+filename])
    assert len(blob)>1024 and len(blob)<=32*1024*1024,filename
    lines.append(hashlib.sha256(blob).hexdigest()+"  "+filename)
tmp=root/"sha256.tmp"
tmp.write_text("\n".join(lines)+"\n")
tmp.replace(root/"sha256.txt")
print("Generated SHA-256 manifest for",len(lines),"recognition models")
PY
