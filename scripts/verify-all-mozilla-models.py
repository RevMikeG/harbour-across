#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
import hashlib
import json
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]

BASE = ROOT / (
    "licensing/evidence/translation-models/mozilla"
)

inventory = json.loads(
    (BASE / "model-inventory.json").read_text()
)

results = []

def digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(
            f, "sha256"
        ).hexdigest()

def already_verified(model):
    path = BASE / "verified" / (model["id"] + ".json")

    if not path.is_file():
        return False

    report = json.loads(path.read_text())

    if (
        report.get("identity_sha256")
        != model["identity_sha256"]
        or report.get("all_files_verified") is not True
    ):
        return False

    work = ROOT / ".build/mozilla-model-audit" / model["id"]

    for item in model["identity"]["files"]:

        for suffix, size_key, hash_key in (
            (".zst", "size", "hash"),
            (".raw", "rawSize", "rawHash")
        ):
            file = work / (item["role"] + suffix)

            if not (
                file.is_file()
                and file.stat().st_size == item[size_key]
                and digest(file) == item[hash_key]
            ):
                return False

    return True

for index, model in enumerate(inventory["models"], 1):

    identity = model["identity"]

    source = identity["source"]
    target = identity["target"]

    print(
        f"\n=== {index}/{len(inventory['models'])}"
        f" | {source} -> {target} ===",
        flush=True
    )

    if already_verified(model):
        print("PASS: Existing verified files rechecked")
        ok = True
    else:
        result = subprocess.run([
            sys.executable,
            str(ROOT / "scripts/verify-mozilla-model.py"),
            source,
            target
        ], cwd=ROOT)

        ok = (
            result.returncode == 0
            and already_verified(model)
        )

    results.append({
        "id": model["id"],
        "identity_sha256": model["identity_sha256"],
        "verified": ok,
        "approved": False
    })

    print("PASS" if ok else "FAIL", model["id"])

passed = sum(r["verified"] for r in results)

(BASE / "batch-verification.json").write_text(
    json.dumps({
        "schema": 1,
        "total": len(results),
        "passed": passed,
        "failed": len(results) - passed,
        "models": results
    }, indent=2) + "\n"
)

print("\n=== FINAL VERIFICATION SUMMARY ===")
print("Models:", len(results))
print("Passed:", passed)
print("Failed:", len(results) - passed)
print("Public approvals: 0")

sys.exit(0 if passed == len(results) else 1)
