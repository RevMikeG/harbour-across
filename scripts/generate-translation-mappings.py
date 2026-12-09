#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
import json
import base64
import re

ROOT = Path(__file__).resolve().parents[1]

registry = json.loads(
    (ROOT / "licensing/translation-approvals.json").read_text()
)

report = json.loads(
    (
        ROOT / "licensing/evidence/translation-models"
        / "translatelocally/runtime-compatibility.json"
    ).read_text()
)

results = {
    r["id"]: r for r in report["models"]
}

mappings = []

for model in registry["models"]:

    identity = model["identity"]

    if identity["provider"].lower() != "translatelocally":
        continue

    result = results[model["id"]]

    assert result["installer_passed"]
    assert result["runtime_passed"]

    assert (
        result["archive_sha256"]
        == identity["archive_sha256"]
    )

    if not result["language_tags_missing"]:
        continue

    source = result["source"]
    target = result["target"]

    assert re.fullmatch(r"[a-z]{2,3}", source)
    assert re.fullmatch(r"[a-z]{2,3}", target)

    mappings.append({
        "provider": "TranslateLocally",
        "name": identity["name"],
        "url": identity["url"],
        "checksum": identity["archive_sha256"],
        "source": source,
        "target": target
    })

    print(
        "MAPPED:", identity["name"],
        source, "->", target
    )

assert len(mappings) == 11

payload = base64.b64encode(
    json.dumps(
        mappings,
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

inline const QJsonArray &languageMappings()
{
    static const QJsonArray mappings =
        QJsonDocument::fromJson(
            QByteArray::fromBase64(
""" + lines + """
            )
        ).array();

    return mappings;
}

}
"""

(
    ROOT / "app/translationmappings.generated.h"
).write_text(header)

print("Exact-identity language mappings:", len(mappings))
