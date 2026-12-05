#!/usr/bin/env python3
"""Prepare a local experimental Bergamot pack from reviewed bilingual inputs."""
import argparse
import gzip
import hashlib
import io
import json
import re
import shutil
import subprocess
import tarfile
import tempfile
from pathlib import Path

def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()

def main():
    p = argparse.ArgumentParser(description=__doc__)
    for name in ("from-code", "to-code", "source-name", "target-name", "source-url", "revision", "license", "attribution"):
        p.add_argument("--" + name, required=True)
    for name in ("converter", "model", "source-vocab", "target-vocab", "shortlist", "out"):
        p.add_argument("--" + name, type=Path, required=True)
    p.add_argument("--alphas", action="store_true", help="Input checkpoint already contains calibrated alphas; not an automatic calibration step")
    p.add_argument("--confirm-bilingual", action="store_true", required=True,
                   help="Reviewed model is bilingual and needs no language tags")
    p.add_argument("--max-model-mib", type=int, default=256)
    a = p.parse_args()
    if not all(re.fullmatch(r"[a-zA-Z0-9-]{2,16}", x) for x in (a.from_code, a.to_code)) or a.from_code == a.to_code:
        p.error("Invalid direct language pair")
    if not a.source_url.startswith("https://"):
        p.error("HTTPS provenance URL required")
    if a.license not in {"CC-BY-4.0", "MIT", "Apache-2.0"}:
        p.error("Review the model licence first; only selected permissive licences are accepted")
    for f in (a.converter, a.model, a.source_vocab, a.target_vocab, a.shortlist):
        if not f.is_file() or not f.stat().st_size:
            p.error(f"Missing input: {f}")
    if a.model.suffix != ".npz":
        p.error("A native Marian NPZ checkpoint is required, not Transformers weights")
    if a.source_vocab.suffix not in {".spm", ".model"} or a.target_vocab.suffix not in {".spm", ".model"}:
        p.error("SentencePiece vocabularies required")
    if not a.shortlist.name.endswith(".bin"):
        p.error("A matching prebuilt binary Marian shortlist is required")
    a.out.mkdir(parents=True, exist_ok=True)
    pair = a.from_code + "_" + a.to_code
    archive = a.out / (pair + ".experimental.tar.gz")
    manifest = a.out / (pair + ".experimental.json")
    if archive.exists() or manifest.exists():
        p.error("Output already exists; choose another directory")
    with tempfile.TemporaryDirectory(prefix="lingua-convert-") as tmp:
        root = Path(tmp)
        model = root / ("model.intgemm.alphas.bin" if a.alphas else "model.intgemm8.bin")
        subprocess.run([str(a.converter.resolve()), "-f", str(a.model.resolve()),
                        "-t", str(model), "--gemm-type", "intgemm8"], check=True)
        if not model.is_file() or not 0 < model.stat().st_size <= min(a.max_model_mib, 512)*1048576:
            raise SystemExit("Converted model missing or exceeds mobile size limit")
        if digest(a.source_vocab) == digest(a.target_vocab):
            src = trg = "vocab.spm"
            shutil.copyfile(a.source_vocab, root / src)
        else:
            src, trg = "srcvocab.spm", "trgvocab.spm"
            shutil.copyfile(a.source_vocab, root / src)
            shutil.copyfile(a.target_vocab, root / trg)
        shutil.copyfile(a.shortlist, root / "lex.s2t.bin")
        precision = "int8shiftAlphaAll" if a.alphas else "int8shiftAll"
        (root / "config.intgemm8bitalpha.yml").write_text(
            f"relative-paths: true\nmodels: [{model.name}]\nvocabs: [{src}, {trg}]\n"
            f"shortlist: [lex.s2t.bin, false]\ngemm-precision: {precision}\n"
            "beam-size: 1\nworkspace: 128\nssplit-mode: paragraph\n"
            "mini-batch-words: 1024\nalignment: soft\n", encoding="utf-8")
        provenance = {"source": a.source_url, "revision": a.revision, "license": a.license,
                      "attribution": a.attribution, "from": a.from_code, "to": a.to_code,
                      "converter_sha256": digest(a.converter), "checkpoint_sha256": digest(a.model),
                      "source_vocab_sha256": digest(a.source_vocab), "target_vocab_sha256": digest(a.target_vocab),
                      "shortlist_sha256": digest(a.shortlist), "precision": precision,
                      "changes": "Converted to quantized Marian binary and repackaged for Lingua",
                      "native_validation": "pending"}
        (root / "provenance.json").write_text(json.dumps(provenance, indent=2)+"\n")
        # Stable tar metadata and gzip timestamp make packaging reproducible for identical inputs.
        with archive.open("xb") as raw:
            with gzip.GzipFile(filename="", fileobj=raw, mode="wb", mtime=0) as gz:
                with tarfile.open(fileobj=gz, mode="w") as tar:
                    for f in sorted(root.iterdir()):
                        info = tar.gettarinfo(str(f), arcname=pair+"/"+f.name)
                        info.uid=info.gid=info.mtime=0
                        info.uname=info.gname=""
                        info.mode=0o644
                        with f.open("rb") as data:
                            tar.addfile(info, data)
        manifest.write_text(json.dumps({"archive": archive.name, "checksum": digest(archive),
            "bytes": archive.stat().st_size, "srcTags": {a.from_code: a.source_name},
            "trgTag": a.to_code, "trg": a.target_name, "type": "experimental",
            "provenance": provenance}, indent=2)+"\n")
    print(archive)
    print(manifest)
    print("NOT published: native ARM64 translation, quality and licence checks are required.")

if __name__ == "__main__":
    main()
