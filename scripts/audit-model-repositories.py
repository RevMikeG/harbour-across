#!/usr/bin/env python3
"""Read-only repository audit. Never downloads weights or treats missing hashes as verified."""
import argparse
import json
import re
import urllib.request
from collections import Counter

SOURCES = {
    "TranslateLocally": "https://translatelocally.com/models.json",
    "OPUS-MT": "https://object.pouta.csc.fi/OPUS-MT-models/app/models.json",
    "HPLT": "https://raw.githubusercontent.com/hplt-project/bitextor-mt-models/refs/heads/main/models.json",
    "Mozilla": "https://storage.googleapis.com/moz-fx-translations-data--303e-prod-translations-data/db/models.json",
}
HASH = re.compile(r"^[a-fA-F0-9]{64}$")

def fetch(url):
    with urllib.request.urlopen(url, timeout=45) as response:
        if not response.geturl().startswith("https://"):
            raise ValueError("Non-HTTPS redirect")
        payload = response.read(8 * 1024 * 1024 + 1)
    if len(payload) > 8 * 1024 * 1024:
        raise ValueError("Catalogue too large")
    return json.loads(payload)

def archive_pairs(doc):
    pairs = set()
    for model in doc["models"]:
        if not HASH.fullmatch(str(model.get("checksum", ""))):
            continue
        if not str(model.get("url", "")).startswith("https://"):
            continue
        target = model.get("trgTag")
        for source in model.get("srcTags", {}):
            if target and source != target:
                pairs.add((source, target))
    return pairs

def mozilla_audit(doc):
    pairs, complete = set(), set()
    missing = Counter()
    for versions in doc["models"].values():
        for model in versions:
            if model.get("releaseStatus") != "Release":
                continue
            source, target = model["sourceLanguage"], model["targetLanguage"]
            if source == target:
                continue
            files = model.get("files", {})
            roles = ["model", "lexicalShortlist"]
            roles += ["vocab"] if "vocab" in files else ["srcVocab", "trgVocab"]
            pair = source, target
            pairs.add(pair)
            ok = True
            for role in roles:
                f = files.get(role, {})
                if not HASH.fullmatch(str(f.get("uncompressedHash", ""))):
                    missing[role] += 1
                    ok = False
            if ok:
                complete.add(pair)
    return pairs, complete, missing

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pairs", action="store_true")
    args = parser.parse_args()
    known = set()
    for name, url in SOURCES.items():
        try:
            doc = fetch(url)
            if name == "Mozilla":
                pairs, complete, missing = mozilla_audit(doc)
                print(f"{name}: {len(pairs)} release directions; {len(complete)} with all expected hashes in registry")
                print("Missing hashes by role:", dict(missing))
            else:
                pairs = archive_pairs(doc)
                print(f"{name}: {len(pairs)} archive directions with SHA-256")
            print(f"  Direct non-English directions: {sum('en' not in p and 'eng' not in p for p in pairs)}")
            print(f"  Additional raw-code directions: {len(pairs-known)}")
            if args.pairs:
                print("  " + ", ".join(f"{a}->{b}" for a,b in sorted(pairs)))
            known.update(pairs)
        except (OSError, ValueError, KeyError, TypeError) as exc:
            print(f"{name}: audit failed: {exc}")
    print("Raw catalogue counts are not verified engine compatibility or licence approval.")

if __name__ == "__main__":
    main()
