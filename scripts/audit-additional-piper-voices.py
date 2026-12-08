#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
from urllib.parse import quote
import hashlib
import json
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]

REV = "7e394cbe8861b97c4b4bccbae60f2ce57dcd916f"

REPO = "rhasspy/piper-voices"

BASE = f"https://huggingface.co/{REPO}/resolve/{REV}"

EVIDENCE = ROOT / "licensing/evidence/voices/additional"

EVIDENCE.mkdir(parents=True, exist_ok=True)

candidates = json.loads(
    (
        ROOT / "licensing/evidence/voices/"
        "additional-upstream-candidates.json"
    ).read_text()
)


def fetch(url, path):
    temp = path.with_name(path.name + ".part")

    subprocess.run([
        "curl", "-fsSL",
        "--retry", "3",
        "--connect-timeout", "30",
        "--max-time", "120",
        "--max-filesize", "8388608",
        url,
        "-o", str(temp)
    ], check=True)

    temp.replace(path)


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


results = []

for candidate in candidates:

    voice_id = candidate["id"]

    print("\n===", voice_id, "===", flush=True)

    try:

        model_id = voice_id.removeprefix("piper-")

        locale, name, quality = model_id.split("-", 2)

        language = locale.split("_")[0]

        directory = f"{language}/{locale}/{name}/{quality}"

        model = f"{model_id}.onnx"

        target = EVIDENCE / voice_id

        target.mkdir(parents=True, exist_ok=True)

        encoded = quote(directory, safe="/")

        fetch(
            f"{BASE}/{encoded}/MODEL_CARD",
            target / "MODEL_CARD"
        )

        fetch(
            f"{BASE}/{encoded}/{quote(model)}.json",
            target / "CONFIG.json"
        )

        fetch(
            f"https://huggingface.co/api/models/"
            f"{REPO}/tree/{REV}/{encoded}",
            target / "repository-files.json"
        )

        entries = json.loads(
            (target / "repository-files.json").read_text()
        )

        entry = next(
            item for item in entries
            if item["path"] == f"{directory}/{model}"
        )

        digest = entry["lfs"]["oid"]

        assert re.fullmatch("[0-9a-f]{64}", digest)

        config = json.loads(
            (target / "CONFIG.json").read_text()
        )

        result = {
            **candidate,
            "repository": REPO,
            "revision": REV,
            "model": f"{directory}/{model}",
            "expected_model_sha256": digest,
            "expected_model_size": entry["size"],
            "model_card_sha256": sha256(
                target / "MODEL_CARD"
            ),
            "config_sha256": sha256(
                target / "CONFIG.json"
            ),
            "phoneme_type": config.get(
                "phoneme_type", "espeak"
            ),
            "espeak_voice": config.get(
                "espeak", {}
            ).get("voice"),
            "sample_rate": config.get(
                "audio", {}
            ).get("sample_rate"),
            "num_speakers": config.get("num_speakers"),
            "model_bytes_verified": False,
            "host_tested": False,
            "device_tested": False,
            "distribution_approved": False
        }

        (target / "verification.json").write_text(
            json.dumps(
                result, indent=2,
                ensure_ascii=False
            ) + "\n"
        )

        print("Expected SHA256:", digest)
        print("Phonemization:", result["phoneme_type"])
        print("Speakers:", result["num_speakers"])
        print("PASS: Metadata retrieved")

        results.append(result)

    except Exception as exc:

        print("ERROR:", exc)

        results.append({
            "id": voice_id,
            "error": str(exc),
            "distribution_approved": False
        })

(EVIDENCE / "inventory.json").write_text(
    json.dumps(
        results, indent=2, ensure_ascii=False
    ) + "\n"
)

print("\n=== FINAL SUMMARY ===")

print("Candidates:", len(results))

print("Metadata retrieved:", sum(
    "error" not in r for r in results
))

print("Errors:", sum(
    "error" in r for r in results
))

print("Public distribution approvals: 0")
