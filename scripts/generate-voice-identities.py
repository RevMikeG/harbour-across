#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Generate trusted binary identities, not distribution permissions."""
import argparse
import base64
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ENGLISH = (
    "piper-en_GB-cori-original-medium", "piper-en_GB-cori-high",
    "piper-en_US-kristin-medium", "piper-en_US-norman-medium",
    "piper-en_US-john-medium", "piper-en_US-ljspeech-medium",
    "piper-en_US-ljspeech-high",
)
SWEDISH = "piper-sv_SE-nst-medium"

def require(ok, message):
    if not ok:
        raise ValueError(message)

def compile_identities(registry, evidence):
    require(registry.get("schema") == 1 and registry.get("engine") == "piper-vits",
            "Invalid registry")
    voices = {}
    for v in registry["voices"]:
        require(v["id"] not in voices, "Duplicate voice: " + v["id"])
        voices[v["id"]] = v
    rows = []
    for ident in ENGLISH:
        v = voices[ident]
        c = v["creator_source"]
        l = v["licensing"]
        r = v["creator_licensing_review"]
        require(c.get("configuration_preferred") is True, ident + ": original configuration required")
        require(l.get("model_license") == "LicenseRef-Public-Domain", ident + ": declaration missing")
        require(all(r.get(k) is True for k in (
            "commercial_use_permitted_by_creator", "redistribution_permitted_by_creator",
            "modification_permitted_by_creator")), ident + ": creator review incomplete")
        require(v["development_archive"].get("device_tested") is True, ident + ": prior device validation missing")
        require(c.get("creator") == "Bryce Beattie", ident + ": creator mismatch")
        for key in ("model_sha256", "config_sha256"):
            require(re.fullmatch("[0-9a-f]{64}", c[key]), ident + ": invalid " + key)
        require(bool(l.get("attribution")), ident + ": missing attribution")
        rows.append({
            "id": ident, "engine": "piper-vits", "creator": c["creator"],
            "license": "LicenseRef-Public-Domain (creator declaration)",
            "source_revision": "sha256:" + c["model_sha256"],
            "model_sha256": c["model_sha256"], "config_sha256": c["config_sha256"],
            "attribution": l["attribution"], "public_distribution_approved": False,
            "qualification": "Original creator identity. Final configuration redistribution and applicable third-party and territorial rights remain under review."
        })
    model = "df011f56825a59dd1efc080c38a65a1ef70407e60f63050e9246f43a3d7e471e"
    config = "14f349e8e9ef7734c77a24d63bbb28cec50404d6d4d3d0e7fa4b4c3a20ffa8c1"
    require(evidence.get("model_sha256") == model and evidence.get("config_sha256") == config,
            "Swedish original identity mismatch")
    require(evidence.get("original_model_exact_match") is True and
            evidence.get("original_config_exact_match") is True, "Swedish verification incomplete")
    require(voices[SWEDISH]["upstream"]["model_sha256"] == model, "Swedish registry mismatch")
    rows.append({
        "id": SWEDISH, "engine": "piper-vits",
        "creator": "KBLab, National Library of Sweden",
        "license": "CC0-1.0 (creator repository)",
        "source_revision": "b24ce95d95681edae23794776514f610aa3116db",
        "model_sha256": model, "config_sha256": config,
        "attribution": ["KBLab, National Library of Sweden",
            "https://kb-labb.github.io/posts/2023-05-24-swedish-text-to-speech/index.html"],
        "public_distribution_approved": False,
        "qualification": "Original release binaries match. Separate ONNX redistribution permission remains under review."
    })
    multilingual = (
        ("piper-de_DE-thorsten_cc0-medium", "Thorsten-Voice/Piper-Thorsten-CC0",
         "9beb8542b91ec176ad58adbf9f6085f96b6caa17", "CC0-1.0",
         "3fb6d89734bba7b995e398955722a1aae8ccd237bf64ed67f5256f79300fb62f",
         "d5909431612ff35daa899ed89c26fffa0de037a64559a9e4aecd80c7fddb9c41"),
        ("piper-it_IT-serena-medium", "committa/it_IT-serena-medium",
         "da4ebe46e68553e3d443fb4812e27de7f048a6f1", "CC-BY-4.0",
         "fe4e26b2c1236e2a44d2e295cad564d94a0d8b0a9fca1ccdfd70dd4af3116eb5",
         "14cb4995874138b2792ae07753b5540942124761af9ae6609f9b520f28837881"),
    )
    for ident, repo, revision, licence, model, config in multilingual:
        v = voices[ident]
        c = v["creator_source"]
        l = v["licensing"]
        r = v["creator_licensing_review"]
        require(c.get("repository") == repo and c.get("revision") == revision,
                ident + ": creator repository mismatch")
        require(c.get("model_sha256") == model and c.get("config_sha256") == config,
                ident + ": creator binary mismatch")
        require(c.get("configuration_preferred") is True and
                v["verification"].get("creator_model_identity_verified") is True,
                ident + ": original identity not verified")
        require(l.get("model_license") == licence and bool(l.get("attribution")),
                ident + ": missing licence or attribution")
        require(v["distribution_candidate"].get("distribution") == "candidate" and
                v["distribution_candidate"].get("approved") is False,
                ident + ": candidate evidence missing")
        rows.append({
            "id": ident, "engine": "piper-vits", "creator": c["creator"],
            "license": licence, "source_revision": revision,
            "model_sha256": model, "config_sha256": config,
            "attribution": l["attribution"], "public_distribution_approved": False,
            "qualification": r["qualification"]
        })
    return sorted(rows, key=lambda row: row["id"])

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--check", action="store_true")
    args = p.parse_args()
    rows = compile_identities(
        json.loads((ROOT/"licensing/piper-approvals.json").read_text()),
        json.loads((ROOT/"licensing/evidence/voices/swedish-nst/original-release-verification.json").read_text()))
    encoded = base64.b64encode(json.dumps(rows, sort_keys=True, ensure_ascii=False,
                                        separators=(",", ":")).encode()).decode()
    content = ("// Generated by generate-voice-identities.py; do not edit.\n#pragma once\n"
               "static const char acrossVoiceIdentitiesBase64[] =\n" +
               "\n".join('    "' + encoded[i:i+100] + '"' for i in range(0, len(encoded), 100)) + ";\n")
    path = ROOT/"app/voiceidentities.generated.h"
    if args.check:
        require(path.is_file() and path.read_text() == content, "Stale installed identity catalogue")
    else:
        path.write_text(content)
    print("Trusted private installed identities:", len(rows))
    print("Public approvals granted by identity generator: 0")
if __name__ == "__main__":
    main()
