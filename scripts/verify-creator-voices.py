#!/usr/bin/env python3

from pathlib import Path
import datetime
import hashlib
import json
import subprocess

ROOT = Path(__file__).resolve().parents[1]

BASE = "https://sfo3.digitaloceanspaces.com/bkmdls/"

MODELS = {
    "piper-en_GB-cori-high": "cori-high",
    "piper-en_GB-cori-medium": "cori-med",
    "piper-en_US-kristin-medium": "kristin",
    "piper-en_US-norman-medium": "norman",
    "piper-en_US-ljspeech-medium": "lj-med",
    "piper-en_US-ljspeech-high": "ljspeech",
    "piper-en_US-bryce-medium": "bryce",
    "piper-en_US-john-medium": "john"
}

DOWNLOADS = (
    ROOT / ".build/voice-audit/creator-originals"
)

EVIDENCE = (
    ROOT / "licensing/evidence/voices/creator-originals"
)

DOWNLOADS.mkdir(parents=True, exist_ok=True)
EVIDENCE.mkdir(parents=True, exist_ok=True)

registry = json.loads(
    (ROOT / "licensing/piper-approvals.json").read_text()
)

voices = {
    voice["id"]: voice
    for voice in registry["voices"]
}


def sha256(path):
    h = hashlib.sha256()

    with path.open("rb") as f:
        for chunk in iter(
            lambda: f.read(1024 * 1024), b""
        ):
            h.update(chunk)

    return h.hexdigest()


def download(url, path):
    temp = path.with_name(path.name + ".part")

    subprocess.run([
        "curl",
        "--fail",
        "--location",
        "--retry", "3",
        "--connect-timeout", "30",
        "--max-time", "1800",
        "--max-filesize", "536870912",
        "--output", str(temp),
        url
    ], check=True)

    if temp.stat().st_size <= 0:
        raise ValueError("Empty download")

    temp.replace(path)


results = []

for voice_id, filename in MODELS.items():

    print("\n===", voice_id, "===", flush=True)

    try:
        voice = voices[voice_id]

        model = DOWNLOADS / (filename + ".onnx")
        config = DOWNLOADS / (filename + ".onnx.json")

        model_url = BASE + model.name
        config_url = BASE + config.name

        download(model_url, model)
        download(config_url, config)

        creator_config = json.loads(
            config.read_text()
        )

        pinned_config = json.loads(
            (ROOT / voice["evidence"]["configuration"])
            .read_text()
        )

        model_hash = sha256(model)
        config_hash = sha256(config)

        upstream = voice["upstream"]

        result = {
            "id": voice_id,
            "creator": "Bryce Beattie",
            "retrieved_at": datetime.datetime.now(
                datetime.timezone.utc
            ).isoformat(),
            "creator_model_url": model_url,
            "creator_config_url": config_url,
            "creator_model_sha256": model_hash,
            "creator_config_sha256": config_hash,
            "creator_model_size": model.stat().st_size,
            "pinned_revision": upstream["revision"],
            "pinned_model_sha256":
                upstream["model_sha256"],
            "pinned_config_sha256":
                upstream["config_sha256"],
            "model_exact_match":
                model_hash == upstream["model_sha256"],
            "config_exact_match":
                config_hash == upstream["config_sha256"],
            "config_semantic_match":
                creator_config == pinned_config,
            "distribution_approved": False
        }

        print("Model exact match:",
              result["model_exact_match"])

        print("Config exact match:",
              result["config_exact_match"])

        print("Config semantic match:",
              result["config_semantic_match"])

        (EVIDENCE / (voice_id + ".json")).write_text(
            json.dumps(result, indent=2) + "\n"
        )

        results.append(result)

    except Exception as exc:
        print("ERROR:", exc)

        results.append({
            "id": voice_id,
            "error": str(exc)
        })

summary = {
    "total": len(results),
    "exact_model_matches": sum(
        r.get("model_exact_match") is True
        for r in results
    ),
    "exact_config_matches": sum(
        r.get("config_exact_match") is True
        for r in results
    ),
    "semantic_config_matches": sum(
        r.get("config_semantic_match") is True
        for r in results
    ),
    "errors": sum(
        "error" in r for r in results
    ),
    "distribution_approvals": 0,
    "results": results
}

(EVIDENCE / "verification-results.json").write_text(
    json.dumps(summary, indent=2) + "\n"
)

print("\n=== FINAL SUMMARY ===")

for key, value in summary.items():
    if key != "results":
        print(key, ":", value)

raise SystemExit(1 if summary["errors"] else 0)
