#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
from collections import defaultdict
from urllib.parse import urlsplit, urljoin
import hashlib
import json
import re

ROOT = Path(__file__).resolve().parents[1]

SOURCE = (
    ROOT / "licensing/evidence/"
    "translation-catalogues/mozilla-complete.json"
)

OUTPUT = (
    ROOT / "licensing/evidence/"
    "translation-models/mozilla/model-inventory.json"
)

CDN = "https://firefox-settings-attachments.cdn.mozilla.net/"

HASH = re.compile(r"^[a-fA-F0-9]{64}$")

CODE = re.compile(r"^[a-zA-Z0-9-]{2,16}$")

MAX_FILE = 536870912

rows = json.loads(SOURCE.read_text())["data"]

groups = defaultdict(list)

for row in rows:

    if row.get("version") != "3.0":
        continue

    if row.get("architecture") != "tiny":
        continue

    src = row.get("sourceLanguage", "")
    trg = row.get("targetLanguage", "")

    if (
        not CODE.fullmatch(src)
        or not CODE.fullmatch(trg)
        or src == trg
    ):
        continue

    groups[(src, trg)].append(row)

models = []

for (src, trg), files in sorted(groups.items()):

    roles = sorted(
        row.get("fileType", "")
        for row in files
    )

    if roles not in (
        ["lex", "model", "vocab"],
        ["lex", "model", "srcvocab", "trgvocab"]
    ):
        print("REJECT: ambiguous roles", src, trg)
        continue

    verified = []
    errors = []

    for row in files:

        attachment = row.get("attachment", {})

        role = row["fileType"]

        location = attachment.get("location", "")

        compressed_hash = attachment.get("hash", "")

        raw_hash = row.get("decompressedHash", "")

        size = attachment.get("size", 0)

        raw_size = row.get("decompressedSize", 0)

        if (
            not location
            or location.startswith("/")
            or ":" in location
            or ".." in location.split("/")
            or "\\" in location
            or "%" in location
            or "?" in location
            or "#" in location
        ):
            errors.append(role + ": invalid location")
            continue

        url = urljoin(CDN, location)

        parsed = urlsplit(url)

        if (
            parsed.scheme != "https"
            or parsed.netloc !=
                "firefox-settings-attachments.cdn.mozilla.net"
        ):
            errors.append(role + ": invalid host")
            continue

        if not (
            HASH.fullmatch(compressed_hash)
            and HASH.fullmatch(raw_hash)
        ):
            errors.append(role + ": invalid checksum")
            continue

        if not (
            type(size) is int
            and type(raw_size) is int
            and 0 < size <= MAX_FILE
            and 0 < raw_size <= MAX_FILE
        ):
            errors.append(role + ": invalid size")
            continue

        verified.append({
            "role": role,
            "url": url,
            "hash": compressed_hash.lower(),
            "rawHash": raw_hash.lower(),
            "size": size,
            "rawSize": raw_size
        })

    if errors:
        print("REJECT:", src, trg, errors)
        continue

    if sum(f["rawSize"] for f in verified) > 1073741824:
        print("REJECT: excessive total size", src, trg)
        continue

    identity = {
        "provider": "Mozilla",
        "source": src,
        "target": trg,
        "version": "3.0",
        "architecture": "tiny",
        "files": sorted(
            verified, key=lambda f: f["role"]
        )
    }

    canonical = json.dumps(
        identity,
        sort_keys=True,
        separators=(",", ":"),
        ensure_ascii=True
    ).encode("utf-8")

    fingerprint = hashlib.sha256(
        canonical
    ).hexdigest()

    models.append({
        "id": f"mozilla-{src}-{trg}-3.0-tiny",
        "identity": identity,
        "identity_sha256": fingerprint,
        "licensing": {
            "model_license": "MPL-2.0",
            "evidence": [
                "licensing/evidence/translation-models/mozilla/README.md",
                "licensing/evidence/translation-models/mozilla/licensing-issue.json",
                "licensing/evidence/translation-models/mozilla/licensing-comments.json"
            ],
            "distribution_method": "direct-upstream",
            "licence_scope_reviewed": False,
            "attribution_reviewed": False
        },
        "verification": {
            "registry_metadata_verified": True,
            "model_bytes_verified": False,
            "device_tested": False
        },
        "approved": False
    })

    print(
        "PASS:", src, "->", trg,
        "|", len(verified), "files",
        "|", fingerprint[:16]
    )

OUTPUT.parent.mkdir(parents=True, exist_ok=True)

OUTPUT.write_text(
    json.dumps({
        "schema": 1,
        "provider": "Mozilla",
        "models": models
    }, indent=2) + "\n"
)

print("\n=== MOZILLA INVENTORY ===")
print("Candidate model sets:", len(models))
print("Individual files:", sum(
    len(m["identity"]["files"])
    for m in models
))
print("Public approvals:", sum(
    m["approved"] for m in models
))
