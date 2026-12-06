#!/usr/bin/env python3

import json
import re
import subprocess
from pathlib import Path
from collections import Counter

root = Path(__file__).resolve().parent.parent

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

assert voices, "No verified voices found"

destination = root / "assets" / "tts-voices.json"
destination.parent.mkdir(parents=True, exist_ok=True)

destination.write_text(
    json.dumps({
        "schema": 1,
        "voices": voices
    }, indent=2, ensure_ascii=False) + "\n"
)

print("VOICE CATALOGUE")
print("===============")
print("Verified voices:", len(voices))
print("Languages:", len(set(v["language"] for v in voices)))
print("Locales:", len(set(v["locale"] for v in voices)))

print("\nVOICES PER LOCALE")

for locale, count in sorted(Counter(
    v["locale"] for v in voices
).items()):
    print(f"{locale:10} {count:4}")

print("\nCatalogue written to:", destination)
