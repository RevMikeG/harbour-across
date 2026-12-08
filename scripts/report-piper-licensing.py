#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
from collections import Counter
import hashlib
import json
import re

ROOT = Path(__file__).resolve().parents[1]

registry = json.loads(
    (ROOT / "licensing/piper-approvals.json").read_text()
)

records = []

for voice in registry["voices"]:

    voice_id = voice["id"]
    upstream = voice["upstream"]

    language = voice_id.split("-")[1].split("_")[0]

    card_path = voice["evidence"].get("model_card")

    card = ""

    if card_path:

        path = ROOT / card_path

        raw = path.read_bytes()

        assert hashlib.sha256(raw).hexdigest() == (
            upstream["model_card_sha256"]
        )

        card = raw.decode("utf-8")

    effective_type = voice.get(
        "effective_phoneme_type",
        voice["phoneme_type"]
    )

    record = {
        "id": voice_id,
        "language": language,
        "phoneme_type": effective_type,
        "host_tested": voice["verification"].get(
            "host_synthesis_tested", False
        ),
        "device_tested": voice["verification"].get(
            "device_tested", False
        ),
        "creator_verified": voice["verification"].get(
            "creator_model_identity_verified", False
        ),
        "creator_declared_license": voice["licensing"].get(
            "creator_declared_license"
        ),
        "model_card": card,
        "urls": sorted(set(re.findall(
            r'https?://[^\s<>"\)]+', card
        ))),
        "approved": voice["distribution"]["approved"]
    }

    records.append(record)

output = ROOT / ".build/piper-licensing-review"
output.mkdir(parents=True, exist_ok=True)

(output / "inventory.json").write_text(
    json.dumps(
        records, indent=2, ensure_ascii=False
    ) + "\n"
)

print("=== NATIVE PIPER LICENSING INVENTORY ===")

print("Total candidates:", len(records))

print("Languages:", len({
    r["language"] for r in records
}))

print("Phonemization:", dict(Counter(
    r["phoneme_type"] for r in records
)))

print("Host tested:", sum(
    r["host_tested"] for r in records
))

print("Device tested:", sum(
    r["device_tested"] for r in records
))

print("Publicly approved:", sum(
    r["approved"] for r in records
))

for language in sorted({
    r["language"] for r in records
}):

    print("\n" + "=" * 60)
    print("LANGUAGE:", language)
    print("=" * 60)

    for record in records:

        if record["language"] != language:
            continue

        print("\nVOICE:", record["id"])
        print("Phonemization:", record["phoneme_type"])
        print("Host tested:", record["host_tested"])
        print("Device tested:", record["device_tested"])
        print("Creator licence:",
              record["creator_declared_license"])

        print("\nORIGINAL MODEL CARD:")

        print(
            record["model_card"]
            or "Creator-direct model; separate evidence."
        )

print("\nPASS: Licensing inventory generated")
