#!/usr/bin/env python3

import json
import re
from pathlib import Path

root = Path(__file__).resolve().parent.parent

catalogue = json.loads(
    (root / "assets/tts-voices.json").read_text()
)

manifest = json.loads(
    (root / "licensing/voice-approvals.json").read_text()
)

def fail(message):
    raise SystemExit("RELEASE BLOCKED: " + message)

if catalogue.get("schema") != 1:
    fail("Unsupported catalogue schema")

if manifest.get("schema") != 1:
    fail("Unsupported approval manifest schema")

if catalogue.get("distribution") != "release":
    fail("Catalogue is not approved for public distribution")

approvals = {}

for entry in manifest["voices"]:
    if entry["id"] in approvals:
        fail("Duplicate approval: " + entry["id"])
    approvals[entry["id"]] = entry

voices = catalogue["voices"]

if not voices:
    fail("Empty release catalogue")

seen = set()

for voice in voices:
    voice_id = voice["id"]

    if voice_id in seen:
        fail("Duplicate voice: " + voice_id)

    seen.add(voice_id)

    approval = approvals.get(voice_id)

    if not approval or approval.get("approved") is not True:
        fail("Unapproved voice: " + voice_id)

    digest = voice.get("sha256", "")

    if not re.fullmatch(r"[0-9a-f]{64}", digest):
        fail("Invalid checksum: " + voice_id)

    if digest != approval.get("verified_archive_sha256"):
        fail("Checksum mismatch: " + voice_id)

    if approval.get("attribution_reviewed") is not True:
        fail("Attribution not reviewed: " + voice_id)

    for field in ("model_license", "source_revision"):
        if not approval.get(field):
            fail("Missing " + field + ": " + voice_id)

    if voice.get("license") != approval["model_license"]:
        fail("Licence mismatch: " + voice_id)

    if voice.get("source_revision") != approval["source_revision"]:
        fail("Source revision mismatch: " + voice_id)

    if voice.get("attribution") != approval.get("attribution", []):
        fail("Attribution mismatch: " + voice_id)

print("PASS: Release catalogue validated")
print("Approved voices:", len(voices))
