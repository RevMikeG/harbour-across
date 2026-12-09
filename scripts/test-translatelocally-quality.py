#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
from datetime import datetime, timezone
import tempfile
import subprocess
import hashlib
import json
import os

ROOT = Path(__file__).resolve().parents[1]

registry = json.loads(
    (ROOT / "licensing/translation-approvals.json").read_text()
)

ENGINE = (
    ROOT / ".build/package-ui/harbour-across-0.3.0"
    / "libacross-engine.so"
)

HARNESS = ROOT / ".build/tests/bergamot-runtime-test"
INSTALLER = ROOT / ".build/tests/model-install-test"
RUNTIME = ROOT / ".build/qemu-runtime"

TESTS = {
    "mt": [
        "Bonġu.",
        "Kif inti?",
        "Grazzi ħafna.",
        "Fejn hu l-istazzjon tal-ferrovija?",
        "Għada se mmur Londra.",
        "Illum it-temp sabiħ.",
        "Jiena ngħix fl-Ingilterra.",
        "Nixtieq nixtri biljett."
    ],
    "tr": [
        "Merhaba, nasılsınız?",
        "Bugün hava çok güzel.",
        "Tren istasyonu nerede?",
        "Yarın Londra'ya gideceğim.",
        "Yardımınız için teşekkür ederim."
    ]
}

results = []

for language, sentences in TESTS.items():

    model_id = (
        f"translatelocally-{language}-en-tiny"
    )

    model = next(
        m for m in registry["models"]
        if m["id"] == model_id
    )

    identity = model["identity"]

    archive = (
        ROOT / ".build/translation-archive-audit"
        / (identity["archive_sha256"] + ".tar.gz")
    )

    with archive.open("rb") as stream:
        assert hashlib.file_digest(
            stream, "sha256"
        ).hexdigest() == identity["archive_sha256"]

    print("\n===", model_id, "===")

    with tempfile.TemporaryDirectory(
        prefix="across-quality-"
    ) as folder:

        temp = Path(folder)

        env = os.environ.copy()
        env["XDG_DATA_HOME"] = str(temp / "data")

        subprocess.run(
            [
                str(INSTALLER),
                str(archive),
                language,
                "en"
            ],
            env=env,
            check=True,
            capture_output=True,
            timeout=180
        )

        configs = list(temp.rglob(
            "config.intgemm8bitalpha.yml.bergamot.yml"
        ))

        assert len(configs) == 1

        for sentence in sentences:

            result = subprocess.run(
                [
                    "timeout", "180",
                    "qemu-aarch64",
                    "-L", str(RUNTIME),
                    "-E", "LD_LIBRARY_PATH=/lib64",
                    str(HARNESS),
                    str(ENGINE),
                    str(configs[0]),
                    sentence
                ],
                capture_output=True,
                timeout=195
            )

            output = result.stdout.decode(
                "utf-8", errors="replace"
            ).strip()

            print("\nINPUT:", sentence)
            print("OUTPUT:", output)
            print("EXIT:", result.returncode)

            results.append({
                "id": model_id,
                "input": sentence,
                "output": output,
                "exit_code": result.returncode,
                "archive_sha256":
                    identity["archive_sha256"]
            })

report = {
    "schema": 1,
    "tested_at":
        datetime.now(timezone.utc).isoformat(),
    "quality_review_pending": True,
    "tests": results
}

path = (
    ROOT / "licensing/evidence/translation-models"
    / "translatelocally/additional-quality-tests.json"
)

path.write_text(
    json.dumps(
        report, indent=2, ensure_ascii=False
    ) + "\n"
)

print("\nRecorded tests:", len(results))
print("Report:", path)
