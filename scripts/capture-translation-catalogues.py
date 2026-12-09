#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
from datetime import datetime, timezone
import hashlib
import json
import subprocess

ROOT = Path(__file__).resolve().parents[1]

DEST = ROOT / "licensing/evidence/translation-catalogues"
DEST.mkdir(parents=True, exist_ok=True)

SOURCES = {
    "translatelocally":
        "https://translatelocally.com/models.json",
    "opus-mt":
        "https://object.pouta.csc.fi/OPUS-MT-models/app/models.json",
    "hplt":
        "https://raw.githubusercontent.com/hplt-project/bitextor-mt-models/refs/heads/main/models.json",
    "mozilla":
        "https://firefox.settings.services.mozilla.com/v1/buckets/main/collections/translations-models-v2/records"
}

results = []

for name, url in SOURCES.items():

    print("\n===", name, "===", flush=True)

    path = DEST / (name + ".json")
    temp = DEST / (name + ".part")

    record = {
        "provider": name,
        "url": url,
        "retrieved_at": datetime.now(
            timezone.utc
        ).isoformat(),
        "success": False
    }

    for options in (
        [],
        ["--http1.1"],
        ["--http1.1", "--tlsv1.2", "--tls-max", "1.2"],
        ["-4", "--http1.1"]
    ):

        temp.unlink(missing_ok=True)

        print("Attempt:", options or "default TLS")

        result = subprocess.run([
            "curl", "-fsSL",
            "--proto", "=https",
            "--proto-redir", "=https",
            "--connect-timeout", "15",
            "--max-time", "90",
            "--max-filesize", "16777216",
            *options,
            url,
            "-o", str(temp)
        ], capture_output=True, text=True)

        if result.returncode:
            print(result.stderr.strip())
            continue

        try:
            raw = temp.read_bytes()
            data = json.loads(raw)

            key = (
                "data" if name == "mozilla"
                else "models"
            )

            rows = data[key]

            assert isinstance(rows, list)
            assert rows

            record.update({
                "success": True,
                "entries": len(rows),
                "bytes": len(raw),
                "sha256": hashlib.sha256(raw).hexdigest(),
                "curl_options": options
            })

            temp.replace(path)

            print("PASS:", len(rows), "entries")
            break

        except Exception as exc:
            print("Invalid catalogue:", exc)

    temp.unlink(missing_ok=True)

    if not record["success"]:
        print("FAIL: Catalogue unavailable")
        record["previous_snapshot_retained"] = path.exists()

    results.append(record)

(DEST / "capture-results.json").write_text(
    json.dumps(results, indent=2) + "\n"
)

print("\n=== FINAL RESULTS ===")

for record in results:
    print(
        record["provider"],
        "PASS" if record["success"] else "FAIL",
        record.get("entries", "")
    )

print("Successful providers:", sum(
    r["success"] for r in results
), "/ 4")
