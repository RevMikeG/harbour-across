#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Prepare release-ready bytes locally; does not publish or grant approval."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
E = ROOT / "licensing/evidence/voices/multilingual-creators/thorsten"
B = ROOT / "scripts/prepare-piper-voice-pack.py"
ID = "piper-de_DE-thorsten_cc0-medium"
MODEL = "3fb6d89734bba7b995e398955722a1aae8ccd237bf64ed67f5256f79300fb62f"
CONFIG = "d5909431612ff35daa899ed89c26fffa0de037a64559a9e4aecd80c7fddb9c41"
CHAIN = [
    ("repository", "Thorsten-Voice/Piper-Thorsten-CC0", "9beb8542b91ec176ad58adbf9f6085f96b6caa17", "Thorsten-Voice/Piper-Base", "README.md"),
    ("base-repository", "Thorsten-Voice/Piper-Base", "41fb90aa991fc17c903b7db72a450c297130811d", "Thorsten-Voice/Piper-Scratch", "BASE-README.md"),
    ("scratch-repository", "Thorsten-Voice/Piper-Scratch", "d3a970797980dbc61b50bba8852a1728426d46bc", None, "SCRATCH-README.md"),
    ("dataset-repository", "Thorsten-Voice/TV-44kHz-Full", "2b61b98fa8f99abd1ce1587b4bf413d6ebc217d5", None, "DATASET-README.md")
]
def require(ok, message):
    if not ok:
        raise ValueError(message)

source = B.read_text()
def replace(old, new):
    global source
    require(source.count(old) == 1, "Unexpected builder source: " + old[:80])
    source = source.replace(old, new, 1)
replace('ROOT / ".build/voice-audit/creator-originals"', 'ROOT / ".build/voice-audit/multilingual-creators"')
replace("    # Preserve the pinned upstream model card when applicable.",
        "    documents.update(final_documents(voice, source))\n    # Preserve the pinned upstream model card when applicable.")
require(source.count('"distribution": "development"') == 3, "Unexpected distribution fields")
source = source.replace('"distribution": "development"', '"distribution": "release"')
ns = {"__name__": "thorsten_distribution_builder", "__file__": str(B)}
exec(compile(source, str(B), "exec"), ns)
ns["OUTPUT"] = ROOT / ".build/piper-final-distribution"
ns["CREATOR_MODELS"] = {ID: "thorsten/model"}

expected = {"CONFIG.json", "binary-identity.json", "CC0-1.0.txt"}
for key, repo, rev, base, card in CHAIN:
    expected.update((key + ".json", card))
hashes = {}
for line in (E/"SHA256SUMS").read_text().splitlines():
    digest, name = line.split(maxsplit=1)
    require(name in expected and name not in hashes, "Unexpected evidence file: " + name)
    ns["verify"](E/name, digest)
    hashes[name] = digest
require(set(hashes) == expected, "Incomplete evidence checksums")
ns["verify"](E/"CC0-1.0.txt", "a2010f343487d3f7618affe54f789f5487602331c0a8d03f49e9a7c547cf0499")
ns["verify"](E/"CONFIG.json", CONFIG)
ns["verify"](ROOT/".build/voice-audit/multilingual-creators/thorsten/model.onnx", MODEL)

ancestry = []
for key, repo, rev, base, card in CHAIN:
    d = json.loads((E/(key+".json")).read_text())
    c = d["cardData"]
    require(d["id"] == repo and d["sha"] == rev, "Pinned repository mismatch")
    require(c.get("license") == "cc0-1.0" and c.get("base_model") == base, "Ancestry licence or base mismatch")
    if base:
        require("Thorsten-Voice/TV-44kHz-Full" in c.get("datasets", []), "Dataset mismatch")
    ancestry.append({"repository":repo,"revision":rev,"license":"CC0-1.0","base_model":base,
                     "kind":"dataset" if key=="dataset-repository" else "model",
                     "card_sha256":hashes[card]})
require("no third-party checkpoint at all" in (E/"SCRATCH-README.md").read_text(), "Scratch declaration missing")
require("Model, checkpoints, configuration and samples" in (E/"README.md").read_text(), "Model/config grant missing")

registry = json.loads(ns["REGISTRY"].read_text())
rows = [v for v in registry["voices"] if v["id"] == ID]
require(len(rows) == 1, "Expected one Thorsten identity")
v = rows[0]
c = v["creator_source"]
require(c["model_sha256"] == MODEL and c["config_sha256"] == CONFIG and
        c["revision"] == CHAIN[0][2] and c["configuration_preferred"] is True, "Registry mismatch")
require(v["licensing"]["model_license"] == "CC0-1.0", "Registry licence mismatch")
require(v["distribution"]["approved"] is False, "Already approved; refusing replacement")
require(v["distribution_candidate"]["sha256"] == "6adffa58e97ac13f0a6eb48e31402bb4c199a5d6632017149fa8cc0e685d34b4", "Candidate identity mismatch")
ns["verify"](ROOT/".build/piper-release-candidates"/(ID+".tar.bz2"), v["distribution_candidate"]["sha256"])

def final_documents(voice, source):
    attribution = ("# Credits\n\nVoice, recordings, datasets and training: Thorsten Müller / Thorsten-Voice\n"
                   "https://www.thorsten-voice.de\n"
                   "https://huggingface.co/Thorsten-Voice/Piper-Thorsten-CC0\n\n"
                   "Piper: Michael Hansen and the Open Home Foundation contributors.\n"
                   "https://github.com/OHF-Voice/piper1-gpl\n")
    notice = ("# Voice licensing\n\nCC0 1.0 Universal: model and configuration as distributed by the creator.\n"
              "https://creativecommons.org/publicdomain/zero/1.0/\n"
              "Full legal text: CC0-1.0.txt. Attribution is appreciated but not required.\n\n"
              "Across has repackaged the original ONNX and configuration unchanged. "
              "Piper and eSpeak NG are separate software components with separate licences.\n\n"
              "Provenance is based on pinned creator declarations; training and checkpoint export have not been independently reproduced. "
              "The scratch model card leaves training code version and commit unspecified.\n")
    prov = dict(source, repository=CHAIN[0][1], revision=CHAIN[0][2],
                ancestry=ancestry, evidence_sha256=hashes,
                independently_reproduced_training=False, independently_reproduced_export=False)
    return {"LICENSING.md":notice.encode(), "ATTRIBUTION.md":attribution.encode(),
            "CC0-1.0.txt":(E/"CC0-1.0.txt").read_bytes(),
            "PROVENANCE.json":ns["json_bytes"](prov),
            "CREATOR_MODEL_CARD.md":(E/"README.md").read_bytes()}
ns["final_documents"] = final_documents
result = ns["build"](v)
require(result["approved"] is False and result["distribution"] == "release", "Unexpected approval")
report = dict(result, model_sha256=MODEL, config_sha256=CONFIG, source_revision=CHAIN[0][2],
              license="CC0-1.0", evidence_sha256=hashes, published=False)
(ns["OUTPUT"]/"thorsten-final-identity.json").write_bytes(ns["json_bytes"](report))
print("PASS: Final distribution archive prepared locally")
print("Public approval unchanged; no upload performed")
