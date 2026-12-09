#!/usr/bin/env python3

import argparse
import json
import re
import subprocess
from pathlib import Path
from collections import Counter

root = Path(__file__).resolve().parent.parent

parser = argparse.ArgumentParser(
    description="Generate the Across voice catalogue"
)
parser.add_argument(
    "--development",
    action="store_true",
    help="Include unapproved voices for internal testing"
)
args = parser.parse_args()

# Public downloads come exclusively from the compiled Piper approval registry.
# The original Sherpa discovery path below is internal-development only.
if not args.development:
    import runpy
    compiler = runpy.run_path(str(root / "scripts/generate-voice-allowlist.py"))
    rows = compiler["compile_registry"](json.loads(
        (root / "licensing/piper-approvals.json").read_text()))
    if not rows:
        raise SystemExit("RELEASE BLOCKED: No approved voices")
    voices = []
    for row in rows:
        match = re.fullmatch(
            r"piper-([a-z]{2,3})_([A-Z]{2})-([A-Za-z0-9_-]+)-(x_low|low|medium|high)",
            row["id"])
        if not match:
            raise SystemExit("Invalid approved voice ID: " + row["id"])
        lang, region, name, quality = match.groups()
        voices.append(dict(row, language=lang, region=region,
            locale=lang + "_" + region,
            name="Thorsten CC0" if row["id"] == "piper-de_DE-thorsten_cc0-medium"
            else name.replace("_", " ").title(), quality=quality))
    destination = root / "assets/tts-voices.json"
    temporary = destination.with_suffix(".json.tmp")
    temporary.write_text(json.dumps({"schema": 1, "distribution": "release",
        "voices": voices}, indent=2, ensure_ascii=False) + "\n")
    temporary.replace(destination)
    print("Approved Piper voices:", len(voices))
    raise SystemExit(0)


approval_path = root / "licensing" / "voice-approvals.json"

approvals = {}

if not args.development:
    manifest = json.loads(approval_path.read_text())

    if manifest.get("schema") != 1:
        raise SystemExit("Unsupported approval manifest schema")

    for entry in manifest["voices"]:
        if entry["id"] in approvals:
            raise SystemExit(
                f"Duplicate approval entry: {entry['id']}"
            )
        approvals[entry["id"]] = entry



repo = "k2-fsa/sherpa-onnx"

release = json.loads(subprocess.check_output([
    "gh", "api",
    f"repos/{repo}/releases/tags/tts-models"
]))

release_id = release["id"]

raw_pages = subprocess.check_output([
    "gh", "api", "--paginate",
    f"repos/{repo}/releases/{release_id}/assets?per_page=100"
]).decode('utf-8')

pages = []
decoder = json.JSONDecoder()

while raw_pages.strip():
    raw_pages = raw_pages.lstrip()
    page, offset = decoder.raw_decode(raw_pages)
    pages.append(page)
    raw_pages = raw_pages[offset:]


assets = [
    asset
    for page in pages
    for asset in page
]

voices = []

for asset in assets:
    name = asset["name"]

    if not name.startswith("vits-piper-"):
        continue

    if not name.endswith(".tar.bz2"):
        continue

    voice_id = name[:-8]

    match = re.fullmatch(
        r"vits-piper-([a-z]{2,3})_([A-Z]{2})-"
        r"([a-zA-Z0-9_-]+)-(x_low|low|medium|high)",
        voice_id
    )

    if not match:
        continue

    language, region, voice, quality = match.groups()

    digest = asset.get("digest") or ""

    if not re.fullmatch(r"sha256:[0-9a-f]{64}", digest):
        continue

    voices.append({
        "id": voice_id,
        "language": language,
        "region": region,
        "locale": language + "_" + region,
        "name": voice.replace("_", " ").title(),
        "quality": quality,
        "size": asset["size"],
        "sha256": digest.split(":", 1)[1],
        "url": asset["browser_download_url"]
    })

voices.sort(
    key=lambda v: (
        v["language"],
        v["region"],
        v["name"],
        v["quality"]
    )
)

assert voices, "No checksum-bearing voices found"

if not args.development:
    approved_voices = []

    for voice in voices:
        approval = approvals.get(voice["id"])

        if not approval or approval.get("approved") is not True:
            continue

        if approval.get("verified_archive_sha256") != voice["sha256"]:
            raise SystemExit(
                f"Approved archive checksum changed: {voice['id']}"
            )

        for field in ("model_license", "source_revision"):
            if not approval.get(field):
                raise SystemExit(
                    f"Missing {field}: {voice['id']}"
                )

        if approval.get("attribution_reviewed") is not True:
            raise SystemExit(
                f"Attribution not reviewed: {voice['id']}"
            )

        voice["license"] = approval["model_license"]
        voice["source_revision"] = approval["source_revision"]
        voice["attribution"] = approval.get("attribution", [])

        approved_voices.append(voice)

    voices = approved_voices

    if not voices:
        raise SystemExit(
            "RELEASE BLOCKED: No approved voices. "
            "Existing catalogue has not been changed."
        )
else:
    print("WARNING: Internal development catalogue")
    print("Contains voices not cleared for public release")


destination = root / "assets" / "tts-voices.json"
destination.parent.mkdir(parents=True, exist_ok=True)

destination.write_text(
    json.dumps({
        "schema": 1,
        "distribution": (
            "development" if args.development else "release"
        ),
        "voices": voices
    }, indent=2, ensure_ascii=False) + "\n"
)

print("VOICE CATALOGUE")
print("===============")
print("Included voices:", len(voices))
print("Languages:", len(set(v["language"] for v in voices)))
print("Locales:", len(set(v["locale"] for v in voices)))

print("\nVOICES PER LOCALE")

for locale, count in sorted(Counter(
    v["locale"] for v in voices
).items()):
    print(f"{locale:10} {count:4}")

print("\nCatalogue written to:", destination)
