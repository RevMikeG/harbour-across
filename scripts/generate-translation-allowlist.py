#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
from urllib.parse import urlsplit
import base64
import json
import hashlib
import re

ROOT = Path(__file__).resolve().parents[1]

REGISTRY = ROOT / "licensing/translation-approvals.json"
OUTPUT = ROOT / "app/translationallowlist.generated.h"

HASH = re.compile(r"^[a-f0-9]{64}$")
CODE = re.compile(r"^[a-z0-9-]{2,16}$")

MAX_FILE = 536870912


def require(condition, message):

    if not condition:
        raise ValueError(message)


def valid_url(value):

    if not isinstance(value, str):
        return False

    u = urlsplit(value)

    return (
        u.scheme == "https"
        and bool(u.hostname)
        and not u.username
        and not u.password
        and not u.fragment
    )


def valid_hash(value):

    return (
        isinstance(value, str)
        and HASH.fullmatch(value) is not None
    )


def valid_size(value):

    return (
        type(value) is int
        and 0 < value <= MAX_FILE
    )


def valid_direction(source, target):

    return (
        isinstance(source, str)
        and isinstance(target, str)
        and CODE.fullmatch(source)
        and CODE.fullmatch(target)
        and source != target
    )


def compile_model(model):

    if model.get("approved") is not True:
        return []

    identity = model["identity"]
    licensing = model["licensing"]
    verification = model["verification"]

    review = model.get("release_review", {})

    provider = identity["provider"].lower()

    require(
        provider in (
            "mozilla", "translatelocally",
            "opus-mt", "hplt"
        ),
        "Unknown provider"
    )

    require(
        licensing.get("model_license") in (
            "MPL-2.0", "CC-BY-SA-4.0"
        ),
        "Unsupported or unresolved licence"
    )

    require(
        licensing.get("licence_scope_reviewed") is True,
        "Licence scope not reviewed"
    )

    require(
        licensing.get("attribution_reviewed") is True,
        "Attribution not reviewed"
    )

    require(
        licensing.get("distribution_method")
        == "direct-upstream",
        "Unexpected distribution method"
    )

    require(
        review.get("language_identity_reviewed") is True,
        "Language identity not reviewed"
    )

    require(
        review.get("compatibility_reviewed") is True,
        "Technical compatibility not reviewed"
    )

    attribution = review.get("attribution")

    require(
        isinstance(attribution, str)
        and attribution.strip(),
        "Missing attribution"
    )

    notice = review.get("licence_url")

    require(
        valid_url(notice),
        "Missing licence URL"
    )

    evidence = licensing.get("evidence", [])

    require(
        isinstance(evidence, list) and evidence,
        "Missing licensing evidence"
    )

    result = []

    metadata = {
        "approved": True,
        "id": model["id"],
        "license": licensing["model_license"],
        "attribution": attribution,
        "license_url": notice
    }

    if provider == "mozilla":

        require(
            verification.get("model_bytes_verified") is True,
            "Mozilla files not verified"
        )

        require(
            identity["version"] == "3.0"
            and identity["architecture"] == "tiny",
            "Unexpected Mozilla architecture"
        )

        source = identity["source"]
        target = identity["target"]

        require(
            valid_direction(source, target),
            "Invalid Mozilla direction"
        )

        files = sorted(
            identity["files"],
            key=lambda f: f["role"]
        )

        roles = [f["role"] for f in files]

        require(
            roles in (
                ["lex", "model", "vocab"],
                ["lex", "model", "srcvocab", "trgvocab"]
            ),
            "Invalid Mozilla component inventory"
        )

        for f in files:

            require(
                valid_url(f["url"])
                and urlsplit(f["url"]).hostname ==
                    "firefox-settings-attachments.cdn.mozilla.net",
                "Invalid Mozilla attachment URL"
            )

            require(
                valid_hash(f["hash"])
                and valid_hash(f["rawHash"]),
                "Invalid Mozilla checksum"
            )

            require(
                valid_size(f["size"])
                and valid_size(f["rawSize"]),
                "Invalid Mozilla file size"
            )

        require(
            sum(f["rawSize"] for f in files)
            <= 1073741824,
            "Mozilla expanded size exceeds limit"
        )

        result.append({
            **metadata,
            "identity": {
                "provider": provider,
                "source": source,
                "target": target,
                "version": identity["version"],
                "architecture": identity["architecture"],
                "files": files
            }
        })

    else:

        require(
            verification.get("archive_verified") is True,
            "Archive not verified"
        )

        require(
            valid_url(identity["url"])
            and valid_hash(identity["archive_sha256"])
            and valid_size(identity["archive_size"]),
            "Invalid archive identity"
        )

        directions = review.get("directions", [])

        require(
            isinstance(directions, list) and directions,
            "No explicitly reviewed directions"
        )

        seen = set()

        for direction in directions:

            source = direction["source"]
            target = direction["target"]

            require(
                valid_direction(source, target),
                "Invalid archive language direction"
            )

            require(
                (source, target) not in seen,
                "Duplicate approved direction"
            )

            seen.add((source, target))

            result.append({
                **metadata,
                "archive_size": identity["archive_size"],
                "identity": {
                    "provider": provider,
                    "source": source,
                    "target": target,
                    "name": identity["name"],
                    "url": identity["url"],
                    "archive_sha256":
                        identity["archive_sha256"]
                }
            })

    return result


def compile_registry(registry):

    require(
        registry.get("schema") == 1,
        "Unsupported registry schema"
    )

    require(
        registry.get("application") == "Across",
        "Unexpected application"
    )

    require(
        registry["policy"]["default_approval"] is False,
        "Registry must default to denial"
    )

    models = registry["models"]

    require(
        len({m["id"] for m in models}) == len(models),
        "Duplicate model IDs"
    )

    approved = []
    seen = set()

    for model in models:

        for entry in compile_model(model):

            key = json.dumps(
                entry["identity"], sort_keys=True
            )

            require(
                key not in seen,
                "Duplicate approved identity"
            )

            seen.add(key)
            approved.append(entry)

    return approved


def main():

    raw = REGISTRY.read_bytes()

    try:
        registry = json.loads(raw)
        approved = compile_registry(registry)

    except (ValueError, KeyError, TypeError) as exc:
        raise SystemExit(
            "RELEASE BLOCKED: " + str(exc)
        )

    payload = base64.b64encode(
        json.dumps(
            approved,
            ensure_ascii=False,
            separators=(",", ":")
        ).encode("utf-8")
    ).decode("ascii")

    lines = "\n".join(
        '        "' + payload[i:i+100] + '"'
        for i in range(0, len(payload), 100)
    )

    header = """// SPDX-License-Identifier: MPL-2.0
// Automatically generated. Do not edit.

#pragma once

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>

namespace TranslationApproval {

inline const QJsonArray &approvedModels()
{
    static const QJsonArray models =
        QJsonDocument::fromJson(
            QByteArray::fromBase64(
""" + lines + """
            )
        ).array();

    return models;
}

}
"""

    temporary = OUTPUT.with_suffix(".tmp")

    temporary.write_text(header)
    temporary.replace(OUTPUT)

    print(
        "Registry SHA256:",
        hashlib.sha256(raw).hexdigest()
    )

    print("Registered candidates:", len(registry["models"]))
    print("Compiled public approvals:", len(approved))
    print("PASS: Translation allowlist generated")


if __name__ == "__main__":
    main()
