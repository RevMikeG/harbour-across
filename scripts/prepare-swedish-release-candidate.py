#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Build a private Swedish NST distribution candidate using the existing pack builder."""
import importlib.util
import json
import hashlib
from pathlib import Path
import tarfile

ROOT = Path(__file__).resolve().parents[1]
E = ROOT / "licensing/evidence/voices/swedish-nst"
ID = "piper-sv_SE-nst-medium"
MODEL = "df011f56825a59dd1efc080c38a65a1ef70407e60f63050e9246f43a3d7e471e"
CONFIG = "14f349e8e9ef7734c77a24d63bbb28cec50404d6d4d3d0e7fa4b4c3a20ffa8c1"
LICENSE = "a2010f343487d3f7618affe54f789f5487602331c0a8d03f49e9a7c547cf0499"
def require(condition, message):
    if not condition:
        raise ValueError(message)

spec = importlib.util.spec_from_file_location("pack", ROOT / "scripts/prepare-piper-voice-pack.py")
pack = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pack)
pack.OUTPUT = ROOT / ".build/piper-release-candidates"
voice = next(v for v in json.loads(pack.REGISTRY.read_text())["voices"] if v["id"] == ID)
require(voice["upstream"]["model_sha256"] == MODEL, "Registry identity mismatch")
config = E / "CREATOR-PINNED-CONFIG.json"
pack.verify(config, CONFIG)
pack.verify(E / "CC0-1.0.txt", LICENSE)
model = ROOT / ".build/voice-audit/batch" / voice["legacy_id"] / "piper.onnx"
pack.verify(model, MODEL)
original = ROOT / ".build/voice-audit/swedish-original/voice-sv-se-nst-medium.tar.gz"
pack.verify(original, (E / "original-release.sha256").read_text().split()[0])
with tarfile.open(original, "r:gz") as t:
    for suffix, digest, size in [(".onnx", MODEL, 63104526), (".onnx.json", CONFIG, 5773)]:
        matches = [m for m in t.getmembers() if m.isfile() and m.name.endswith(suffix)]
        require(len(matches) == 1, "Ambiguous original archive")
        m = matches[0]
        require(m.size == size, "Original size mismatch")
        with t.extractfile(m) as f:
            require(hashlib.file_digest(f, "sha256").hexdigest() == digest, "Original identity mismatch")
metadata = json.loads((E / "creator-pinned-metadata.json").read_text())
require(metadata.get("sha") == "b24ce95d95681edae23794776514f610aa3116db", "Creator revision mismatch")
require(metadata.get("cardData", {}).get("license") == "cc0-1.0" or "license:cc0-1.0" in metadata.get("tags", []), "Missing CC0 metadata")
# Reuse build() in memory, replacing only its source selection and notice/manifest
# construction. Do not modify the development builder or persistent registry.
source = (ROOT / "scripts/prepare-piper-voice-pack.py").read_text()
def replace(old, new):
    global source
    require(source.count(old) == 1, "Builder changed: " + old[:80])
    source = source.replace(old, new, 1)

replace('config = (\n            ROOT / voice["evidence"]["configuration"]\n        )', 'config = CANDIDATE_CONFIG')
replace('config_hash = upstream["config_sha256"]', 'config_hash = CANDIDATE_CONFIG_HASH')
replace('    verify(model, model_hash)', '    source.update(CANDIDATE_PROVENANCE)\n    verify(model, model_hash)')
replace('    # Preserve the pinned upstream model card when applicable.', '''    documents.update(CANDIDATE_DOCUMENTS)
    # Preserve the pinned upstream model card when applicable.''')
replace('    manifest = {', '    manifest = {') 
# Candidate remains explicitly nonpublic; no release gate changes.
source = source.replace('"distribution": "development"', '"distribution": "candidate"')
# Avoid executing main and preserve module file location.
ns = {"__name__": "candidate_builder", "__file__": str(ROOT / "scripts/prepare-piper-voice-pack.py"),
      "CANDIDATE_CONFIG": config, "CANDIDATE_CONFIG_HASH": CONFIG,
      "CANDIDATE_PROVENANCE": {
          "creator": "KBLab, National Library of Sweden",
          "creator_repository": "KBLab/piper-tts-nst-swedish",
          "creator_revision": metadata["sha"],
          "original_release": "https://github.com/rhasspy/piper/releases/download/v0.0.2/voice-sv-se-nst-medium.tar.gz",
          "original_archive_sha256": pack.sha256(original),
          "checkpoint_export_reproduced": False,
          "original_release_binary_identity_verified": True
      },
      "CANDIDATE_DOCUMENTS": {
          "CC0-1.0.txt": (E / "CC0-1.0.txt").read_bytes(),
          "LICENSING.md": ("# Swedish NST licensing review\n\n"
              "Private distribution candidate; public redistribution not approved.\n\n"
              "KBLab's pinned creator repository declares CC0-1.0. The exported ONNX "
              "and original configuration match the creator-recommended 2023 archive byte for byte. "
              "No separate explicit ONNX licence declaration has been established. "
              "The checkpoint export has not been reproduced.\n\n"
              "The upstream model card reports CC0 training data and training from scratch. "
              "Historical dataset catalogue URLs sbr-17 and sbr-18 returned HTTP 404; "
              "the creator article references sbr-18, while the Piper card references sbr-17. "
              "Independent dataset licence confirmation remains incomplete.\n").encode(),
          "ATTRIBUTION.md": ("# Attribution\n\nKBLab, National Library of Sweden.\n\n"
              "Faton Rekathati, Swedish Speech Synthesis (24 May 2023).\n"
              "https://kb-labb.github.io/posts/2023-05-24-swedish-text-to-speech/index.html\n\n"
              "https://huggingface.co/KBLab/piper-tts-nst-swedish\n\n"
              "Packaged for Across; model and original configuration unchanged.\n").encode(),
          "CREATOR_README.md": (E / "CREATOR-PINNED-README.md").read_bytes(),
          "ORIGINAL_RELEASE.json": (E / "original-release-verification.json").read_bytes()
      }}
exec(compile(source, ns["__file__"], "exec"), ns)
ns["OUTPUT"] = pack.OUTPUT
result = ns["build"](voice)
require(result["approved"] is False, "Unexpected approval")
(pack.OUTPUT / "swedish-candidate-identity.json").write_bytes(pack.json_bytes(result))
print("PASS: Private candidate built; approval remains false")
