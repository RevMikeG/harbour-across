#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Build two private creator-original candidates; never grant public approval."""
import copy
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
E = ROOT / "licensing/evidence/voices/multilingual-creators"
M = ROOT / ".build/voice-audit/multilingual-creators"
BUILDER = ROOT / "scripts/prepare-piper-voice-pack.py"
SPECS = {
    "thorsten": {
        "id": "piper-de_DE-thorsten_cc0-medium",
        "repository": "Thorsten-Voice/Piper-Thorsten-CC0",
        "revision": "9beb8542b91ec176ad58adbf9f6085f96b6caa17",
        "model": "onnx/de_DE-thorsten_cc0-medium.onnx",
        "model_sha256": "3fb6d89734bba7b995e398955722a1aae8ccd237bf64ed67f5256f79300fb62f",
        "config_sha256": "d5909431612ff35daa899ed89c26fffa0de037a64559a9e4aecd80c7fddb9c41",
        "creator": "Thorsten Müller",
        "license": "CC0-1.0", "metadata_license": "cc0-1.0",
        "dataset": "Thorsten-Voice/TV-44kHz-Full",
        "dataset_license": "CC0-1.0",
        "training": "Piper-Scratch -> Piper-Base -> final voice; creator reports exclusively his own CC0 recordings.",
        "qualification": "Creator explicitly dedicates model, checkpoints, configuration and samples to CC0. Pinned base and dataset evidence still to be retained; technical and final approval pending.",
        "attribution": ["Voice, recordings, datasets and training: Thorsten Müller / Thorsten-Voice", "https://www.thorsten-voice.de"],
        "voice": "de"
    },
    "serena": {
        "id": "piper-it_IT-serena-medium",
        "repository": "committa/it_IT-serena-medium",
        "revision": "da4ebe46e68553e3d443fb4812e27de7f048a6f1",
        "model": "it_IT-serena-medium.onnx",
        "model_sha256": "fe4e26b2c1236e2a44d2e295cad564d94a0d8b0a9fca1ccdfd70dd4af3116eb5",
        "config_sha256": "14cb4995874138b2792ae07753b5540942124761af9ae6609f9b520f28837881",
        "creator": "Marco Baccarani / Committa",
        "license": "CC-BY-4.0", "metadata_license": "cc-by-4.0",
        "dataset": "committa/serena-synthetic-it-28h",
        "dataset_license": "CC-BY-4.0 (reported; dataset review pending)",
        "training": "Piper trained from scratch according to historical card; synthetic Qwen3-TTS CustomVoice Serena reference and Base ICL generation.",
        "qualification": "Creator explicitly licenses distributed model files under CC BY 4.0. Underlying Qwen3-TTS voice recording provenance and consent not independently verified. Creator references 28h dataset; historical Piper card references 27h. Exact model and config match.",
        "attribution": ["it_IT-serena-medium by Marco Baccarani.", "Company: Committa — https://committa.it", "Source: https://huggingface.co/committa/it_IT-serena-medium", "License: CC BY 4.0 — https://creativecommons.org/licenses/by/4.0/"],
        "voice": "it"
    }
}

def require(ok, message):
    if not ok:
        raise ValueError(message)

source = BUILDER.read_text()
def replace(old, new):
    global source
    require(source.count(old) == 1, "Unexpected builder source: " + old[:80])
    source = source.replace(old, new, 1)
replace('ROOT / ".build/voice-audit/creator-originals"', 'ROOT / ".build/voice-audit/multilingual-creators"')
replace("    # Preserve the pinned upstream model card when applicable.",
        "    documents.update(candidate_documents(voice, source))\n    # Preserve the pinned upstream model card when applicable.")
require(source.count('"distribution": "development"') == 3, "Unexpected distribution fields")
source = source.replace('"distribution": "development"', '"distribution": "candidate"')
ns = {"__name__": "multilingual_candidate_builder", "__file__": str(BUILDER)}
exec(compile(source, str(BUILDER), "exec"), ns)
ns["OUTPUT"] = ROOT / ".build/piper-release-candidates"
ns["CREATOR_MODELS"] = {s["id"]: n + "/model" for n,s in SPECS.items()}
registry_path = ns["REGISTRY"]
registry = json.loads(registry_path.read_text())
require(registry.get("schema") == 1 and registry.get("engine") == "piper-vits", "Wrong registry")
voices = {v["id"]: v for v in registry["voices"]}
require(len(voices) == len(registry["voices"]), "Duplicate IDs")
prepared = []
for name, s in SPECS.items():
    e = E / name
    meta = json.loads((e / "repository.json").read_text())
    require(meta.get("id") == s["repository"] and meta.get("sha") == s["revision"], "Repository identity mismatch")
    require(meta.get("cardData", {}).get("license") == s["metadata_license"], "Creator licence mismatch")
    require(s["dataset"] in meta["cardData"].get("datasets", []), "Dataset identity mismatch")
    ns["verify"](M / name / "model.onnx", s["model_sha256"])
    ns["verify"](e / "CONFIG.json", s["config_sha256"])
    require((M / name / "model.onnx").stat().st_size == 63516051, "Unexpected model size")
    config = json.loads((e / "CONFIG.json").read_text())
    require(config.get("num_speakers") == 1 and config.get("phoneme_type") == "espeak"
            and config.get("espeak", {}).get("voice") == s["voice"]
            and config.get("audio", {}).get("sample_rate") == 22050, "Configuration mismatch")
    card = (e / "README.md").read_text()
    require(("CC0 1.0 Universal" in card and "Piper-Scratch" in card) if name == "thorsten"
            else ("CC BY 4.0 license applies to the voice model files" in card
                  or "CC BY 4.0 license applies to the voice model files distributed" in card),
            "Expected creator declaration absent")
    ident = s["id"]
    old = voices.get(ident)
    if old:
        require(old["distribution"]["approved"] is False, "Already approved; refusing modification")
        require(old["upstream"]["model_sha256"] == s["model_sha256"] and
                old["upstream"]["config_sha256"] == s["config_sha256"], "Existing identity mismatch")
        v = copy.deepcopy(old)
    else:
        require(name == "thorsten", "Existing Serena entry missing")
        v = {"id": ident, "legacy_id": None, "engine": "piper-vits",
             "phoneme_type": "espeak", "upstream": {
                "repository": s["repository"], "revision": s["revision"],
                "model": s["model"], "model_size": 63516051,
                "model_sha256": s["model_sha256"], "config_sha256": s["config_sha256"],
                "model_card_sha256": ns["sha256"](e / "README.md")},
             "evidence": {"model_card": str((e / "README.md").relative_to(ROOT)),
                          "configuration": str((e / "CONFIG.json").relative_to(ROOT)),
                          "verification": str((e / "binary-identity.json").relative_to(ROOT))},
             "verification": {}, "distribution": {"approved": False, "archive_sha256": None,
                                                        "archive_size": None, "url": None}}
    url = "https://huggingface.co/" + s["repository"]
    pinned = url + "/resolve/" + s["revision"] + "/"
    v["creator_source"] = {"creator": s["creator"], "repository": s["repository"],
        "revision": s["revision"], "model_url": pinned + s["model"],
        "config_url": pinned + s["model"] + ".json", "model_sha256": s["model_sha256"],
        "config_sha256": s["config_sha256"], "config_evidence": str((e / "CONFIG.json").relative_to(ROOT)),
        "configuration_preferred": True}
    v["licensing"].update({}) if "licensing" in v else None
    v.setdefault("licensing", {}).update({
        "model_license": s["license"], "creator_declared_license": s["license"],
        "dataset_license": s["dataset_license"], "base_model_license": None,
        "creator": s["creator"], "attribution": s["attribution"],
        "evidence_urls": [url + "/tree/" + s["revision"], pinned + "README.md",
                          "https://huggingface.co/datasets/" + s["dataset"]],
        "review_notes": [s["qualification"], s["training"]]})
    v["creator_licensing_review"] = {
        "status": "explicit-creator-model-files-declaration",
        "commercial_use_permitted_by_creator": True,
        "redistribution_permitted_by_creator": True,
        "modification_permitted_by_creator": True,
        "training_base": s["training"], "qualification": s["qualification"],
        "public_distribution_approved": False}
    flags = v.setdefault("verification", {})
    flags.update({"basic_identity_recorded": True, "creator_model_identity_verified": True,
                  "model_license_reviewed": True, "training_provenance_reviewed": False,
                  "base_model_reviewed": False, "attribution_reviewed": False,
                  "device_tested": False, "archive_verified": False})
    prepared.append((name, s, v))

def candidate_documents(v, source):
    name, s = next((n, s) for n,s in SPECS.items() if s["id"] == v["id"])
    e = E / name
    source = dict(source, repository=s["repository"], revision=s["revision"],
                  training=s["training"], dataset=s["dataset"],
                  creator_readme_sha256=ns["sha256"](e / "README.md"))
    notice = ("# Voice licensing\n\nPrivate candidate; public distribution not approved.\n\n"
              + s["creator"] + "\nCreator declaration: " + s["license"] + "\n\n"
              + s["qualification"] + "\n\nOriginal model and configuration unchanged.\n")
    return {"LICENSING.md": notice.encode(),
            "ATTRIBUTION.md": ("# Attribution\n\n" + "\n\n".join(s["attribution"]) + "\n").encode(),
            "PROVENANCE.json": ns["json_bytes"](source),
            "CREATOR_MODEL_CARD.md": (e / "README.md").read_bytes(),
            "RIGHTS_REVIEW.json": ns["json_bytes"](v["creator_licensing_review"])}
ns["candidate_documents"] = candidate_documents

results = []
for name, s, v in prepared:
    result = ns["build"](v)
    require(result["approved"] is False and result["distribution"] == "candidate", "Unexpected approval")
    v["distribution_candidate"] = result
    results.append(result)
    if v["id"] in voices:
        registry["voices"][registry["voices"].index(voices[v["id"]])] = v
    else:
        registry["voices"].append(v)
report = ns["OUTPUT"] / "multilingual-creator-identities.json"
report.write_bytes(ns["json_bytes"]({"schema": 1, "voices": results, "approved": False}))
# Preserve existing registry formatting convention; only write after both packs pass.
registry_path.write_text(json.dumps(registry, indent=2, ensure_ascii=False) + "\n")
print("Private multilingual candidates:", len(results))
print("Registry voices:", len(registry["voices"]))
print("Public approvals granted: 0")
