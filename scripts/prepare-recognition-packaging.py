#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
from pathlib import Path
import json
import hashlib
root=Path(__file__).resolve().parents[1]
p=root/"scripts/package-ui.sh"
s=p.read_text()
anchor='install -m644 "$root/.build/ocr-checksums/sha256.txt" "$stage/$name/ocr-sha256.txt"'
if s.count(anchor)!=1:
    raise SystemExit("Unexpected packaging source anchor")
d=json.loads((root/"licensing/recognition-approvals.json").read_text())
models=d["models"]
if len(models)!=51 or not all(m["approved"] is True for m in models):
    raise SystemExit("Recognition approvals incomplete")
for m in models:
    for e in m["evidence"]:
        if hashlib.sha256((root/e["path"]).read_bytes()).hexdigest()!=e["sha256"]:
            raise SystemExit("Evidence mismatch: "+e["path"])
block='''# Recognition model notices, distinct from engine source licences.
for document in OPENAI-LICENSE OPENAI-README.md GGML-MODEL-CARD.md revision.txt original-revision.txt; do
    install -Dm644 "$root/licensing/evidence/whisper/$document" "$stage/$name/licenses/whisper-models/$document"
done
for document in LICENSE README.md source-revision.txt sha256.txt; do
    install -Dm644 "$root/licensing/evidence/tesseract/$document" "$stage/$name/licenses/tesseract-models/$document"
done
# Keep the legacy checksum file consistent with the reviewed model identities.
cmp "$root/.build/ocr-checksums/sha256.txt" "$root/licensing/evidence/tesseract/sha256.txt"
'''
s=s.replace(anchor,block+anchor)
p.write_text(s)
print("PASS: Recognition model licence packaging")
print("PASS: Reviewed evidence hashes")
print("PASS: Legacy checksum consistency guard installed")
