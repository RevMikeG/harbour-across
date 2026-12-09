#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]

registry = json.loads(
    (ROOT / "licensing/translation-approvals.json").read_text()
)

SOURCE = ROOT / ".build/mozilla-model-audit"
DEST = ROOT / ".build/mozilla-runtime-tests"

NAMES = {
    "model": "model.intgemm.alphas.bin",
    "lex": "lex.s2t.bin",
    "vocab": "vocab.spm",
    "srcvocab": "srcvocab.spm",
    "trgvocab": "trgvocab.spm"
}

count = 0

for model in registry["models"]:

    identity = model["identity"]

    if identity["provider"].lower() != "mozilla":
        continue

    assert model["verification"]["model_bytes_verified"]

    folder = DEST / model["id"]
    folder.mkdir(parents=True, exist_ok=True)

    roles = set()

    for f in identity["files"]:

        role = f["role"]
        roles.add(role)

        source = (
            SOURCE / model["id"] / (role + ".raw")
        ).resolve()

        assert source.is_file(), source
        assert source.stat().st_size == f["rawSize"]

        with source.open("rb") as stream:
            digest = hashlib.file_digest(
                stream, "sha256"
            ).hexdigest()

        assert digest == f["rawHash"], source

        link = folder / NAMES[role]

        if link.is_symlink():
            link.unlink()

        assert not link.exists()

        link.symlink_to(source)

    if "vocab" in roles:
        src_vocab = "vocab.spm"
        trg_vocab = "vocab.spm"
    else:
        src_vocab = "srcvocab.spm"
        trg_vocab = "trgvocab.spm"

    config = (
        "relative-paths: true\n"
        "models: [model.intgemm.alphas.bin]\n"
        f"vocabs: [{src_vocab}, {trg_vocab}]\n"
        "shortlist: [lex.s2t.bin, false]\n"
        "gemm-precision: int8shiftAlphaAll\n"
        "beam-size: 1\n"
        "workspace: 128\n"
        "ssplit-mode: paragraph\n"
        "mini-batch-words: 1024\n"
        "alignment: soft\n"
    )

    (
        folder /
        "config.intgemm8bitalpha.yml.bergamot.yml"
    ).write_text(config)

    print("PREPARED:", model["id"])
    count += 1

assert count == 43

print("\nPrepared models:", count)
