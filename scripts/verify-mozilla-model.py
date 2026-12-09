#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
from datetime import datetime, timezone
import argparse
import hashlib
import json
import subprocess

ROOT = Path(__file__).resolve().parents[1]

parser = argparse.ArgumentParser()
parser.add_argument("source")
parser.add_argument("target")
args = parser.parse_args()

inventory = json.loads(
    (
        ROOT / "licensing/evidence/translation-models/"
        "mozilla/model-inventory.json"
    ).read_text()
)

model_id = (
    f"mozilla-{args.source}-{args.target}-3.0-tiny"
)

model = next(
    m for m in inventory["models"]
    if m["id"] == model_id
)

identity = model["identity"]

work = ROOT / ".build/mozilla-model-audit" / model_id
work.mkdir(parents=True, exist_ok=True)

def digest(path):

    with path.open("rb") as f:
        return hashlib.file_digest(
            f, "sha256"
        ).hexdigest()

results = []

for item in identity["files"]:

    role = item["role"]

    compressed = work / (role + ".zst")
    raw = work / (role + ".raw")

    print("\n=== VERIFYING", role, "===", flush=True)

    if not (
        compressed.is_file()
        and compressed.stat().st_size == item["size"]
        and digest(compressed) == item["hash"]
    ):

        temp = compressed.with_suffix(".part")

        subprocess.run([
            "curl", "-fsSL",
            "--retry", "3",
            "--proto", "=https",
            "--proto-redir", "=https",
            "--connect-timeout", "30",
            "--max-time", "900",
            "--max-filesize", str(item["size"]),
            item["url"],
            "-o", str(temp)
        ], check=True)

        assert temp.stat().st_size == item["size"]
        assert digest(temp) == item["hash"]

        temp.replace(compressed)

    print("PASS: Compressed size and SHA256")

    with raw.open("wb") as output:

        process = subprocess.Popen(
            ["zstd", "-q", "-d", "-c", str(compressed)],
            stdout=subprocess.PIPE
        )

        total = 0

        try:

            while True:

                chunk = process.stdout.read(1048576)

                if not chunk:
                    break

                total += len(chunk)

                if total > item["rawSize"]:
                    raise ValueError(
                        "Decompressed size exceeded"
                    )

                output.write(chunk)

            assert process.wait() == 0

        except BaseException:

            process.kill()
            process.wait()
            raise

    assert raw.stat().st_size == item["rawSize"]
    assert digest(raw) == item["rawHash"]

    print("PASS: Decompressed size and SHA256")

    results.append({
        **item,
        "compressed_verified": True,
        "decompressed_verified": True
    })

evidence = (
    ROOT / "licensing/evidence/translation-models/"
    "mozilla/verified"
)

evidence.mkdir(parents=True, exist_ok=True)

report = {
    "id": model_id,
    "identity_sha256": model["identity_sha256"],
    "verified_at": datetime.now(
        timezone.utc
    ).isoformat(),
    "files": results,
    "all_files_verified": True,
    "device_tested": False,
    "approved": False
}

(evidence / (model_id + ".json")).write_text(
    json.dumps(report, indent=2) + "\n"
)

print("\n=== RESULT ===")
print("Model:", model_id)
print("Verified files:", len(results))
print("PASS: All model files independently verified")
print("Public approval: False")
