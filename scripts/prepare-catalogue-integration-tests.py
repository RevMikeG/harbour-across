#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
import json

ROOT = Path(__file__).resolve().parents[1]

EVIDENCE = ROOT / "licensing/evidence/translation-catalogues"

DEST = ROOT / ".build/catalogue-integration-tests"

DEST.mkdir(parents=True, exist_ok=True)

registry = json.loads(
    (ROOT / "licensing/translation-approvals.json").read_text()
)

entries = []
expected = []

for filename, provider in (
    ("translatelocally.json", "TranslateLocally"),
    ("opus-mt.json", "OPUS-MT"),
    ("hplt.json", "HPLT")
):

    data = json.loads(
        (EVIDENCE / filename).read_text()
    )

    models = data["models"]

    for model in models:

        entry = dict(model)
        entry["linguaRepository"] = provider

        entries.append(entry)

    print("Original catalogue:", provider, len(models))

for model in registry["models"]:

    identity = model["identity"]

    if not model["approved"]:
        continue

    if identity["provider"].lower() == "mozilla":

        source = identity["source"]
        target = identity["target"]

        entries.append({
            "linguaRepository": "Mozilla",
            "srcTags": {source: source},
            "trgTag": target,
            "trg": target,
            "version": identity["version"],
            "type": identity["architecture"],
            "files": identity["files"],
            "url": (
                "https://firefox.settings.services.mozilla.com"
                "/v1/buckets/main/collections/"
                "translations-models-v2/records"
            )
        })

        directions = [{
            "source": source,
            "target": target
        }]

    else:

        directions = model["release_review"]["directions"]

    for direction in directions:

        expected.append({
            "id": model["id"],
            "provider": identity["provider"],
            "source": direction["source"],
            "target": direction["target"]
        })

assert len(expected) == 105

(DEST / "catalogue.json").write_text(
    json.dumps(
        {"models": entries},
        indent=2,
        ensure_ascii=False
    ) + "\n"
)

(DEST / "expected.json").write_text(
    json.dumps(
        expected,
        indent=2,
        ensure_ascii=False
    ) + "\n"
)

print("\nCatalogue entries:", len(entries))
print("Expected approved identities:", len(expected))
print("Fixtures:", DEST)
