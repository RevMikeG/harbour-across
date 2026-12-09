#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
from collections import Counter
import hashlib
import json
import re

ROOT = Path(__file__).resolve().parents[1]

BASE = ROOT / "licensing/evidence/translation-models"

OUTPUT = ROOT / "licensing/translation-approvals.json"

if OUTPUT.exists():
    raise SystemExit(
        "Registry already exists. Refusing to overwrite reviews."
    )

mozilla = json.loads(
    (BASE / "mozilla/model-inventory.json").read_text()
)["models"]

archives = json.loads(
    (BASE / "archives/sample-audit.json").read_text()
)

assert len(mozilla) == 43
assert len(archives) == 79

models = []

for model in mozilla:

    assert model["verification"]["model_bytes_verified"]

    models.append(model)

for record in archives:

    provider = record["provider"]
    name = record["name"]

    verified = record.get("archive_verified", False)

    licenses = set()
    evidence = []

    if verified:

        directory = BASE / "archives" / provider / name

        for notice in record["notices"]:

            if Path(notice["archive_path"]).name != "catalog-entry.yml":
                continue

            path = directory / notice["evidence_file"]

            raw = path.read_bytes()

            assert hashlib.sha256(
                raw
            ).hexdigest() == notice["sha256"]

            evidence.append(
                str(path.relative_to(ROOT))
            )

            licenses.update(
                value.strip().strip("\"'")
                for value in re.findall(
                    r"^\s*license:\s*(.+)$",
                    raw.decode(errors="replace"),
                    re.MULTILINE
                )
            )

    license_id = (
        next(iter(licenses))
        if len(licenses) == 1
        else None
    )

    identity = {
        "provider": provider,
        "name": name,
        "url": record.get("url"),
        "archive_sha256": record.get("archive_sha256"),
        "archive_size": record.get("archive_size")
    }

    if not verified:
        status = "verification-failed"

    elif provider == "hplt":
        status = "licensing-hold"

    elif license_id == "CC-BY-SA-4.0":
        status = "licence-documented"

    else:
        status = "licence-review-required"

    models.append({
        "id": provider + "-" + name,
        "identity": identity,
        "catalogue_metadata": record.get(
            "catalogue_metadata", {}
        ),
        "licensing": {
            "model_license": license_id,
            "evidence": evidence,
            "distribution_method": "direct-upstream",
            "licence_scope_reviewed": False,
            "attribution_reviewed": False
        },
        "verification": {
            "archive_verified": verified,
            "device_tested": False
        },
        "review_status": status,
        "approved": False
    })

assert len(models) == 122
assert len({m["id"] for m in models}) == 122
assert not any(m["approved"] for m in models)

registry = {
    "schema": 1,
    "application": "Across",
    "policy": {
        "default_approval": False,
        "exact_identity_required": True,
        "model_license_required": True,
        "attribution_review_required": True,
        "binary_verification_required": True,
        "language_identity_required": True,
        "preserve_existing_installations": True,
        "distribution_method": "direct-upstream"
    },
    "models": models
}

OUTPUT.write_text(
    json.dumps(
        registry, indent=2, ensure_ascii=False
    ) + "\n"
)

counts = Counter()

for model in models:

    provider = model["identity"]["provider"]

    license_id = model["licensing"].get(
        "model_license"
    ) or "UNRESOLVED"

    counts[(provider, license_id)] += 1

print("=== TRANSLATION APPROVAL REGISTRY ===")

for (provider, license_id), count in sorted(counts.items()):
    print(provider, "|", license_id, "|", count)

print("\nRegistered candidates:", len(models))
print("Public approvals:", sum(
    m["approved"] for m in models
))
