#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
from datetime import datetime, timezone
import hashlib
import subprocess
import tempfile
import json
import time
import os
import re

ROOT = Path(__file__).resolve().parents[1]

REGISTRY = ROOT / "licensing/translation-approvals.json"

ARCHIVES = ROOT / ".build/translation-archive-audit"

INSTALLER = ROOT / ".build/tests/model-install-test"

RUNTIME = ROOT / ".build/qemu-runtime"

HARNESS = ROOT / ".build/tests/bergamot-runtime-test"

ENGINE = (
    ROOT / ".build/package-ui/harbour-across-0.3.0"
    / "libacross-engine.so"
)

REPORT = (
    ROOT / "licensing/evidence/translation-models"
    / "translatelocally/runtime-compatibility.json"
)

REPORT.parent.mkdir(parents=True, exist_ok=True)

WORK = ROOT / ".build/translatelocally-runtime-tests"
WORK.mkdir(parents=True, exist_ok=True)

SENTENCES = {
    "en": "Good morning. I hope you have a wonderful day.",
    "cs": "Dobré ráno. Přeji vám krásný den.",
    "de": "Guten Morgen. Ich wünsche Ihnen einen schönen Tag.",
    "es": "Buenos días. Espero que tenga un día maravilloso.",
    "et": "Tere hommikust. Soovin teile imelist päeva.",
    "is": "Góðan morgun. Ég óska þér yndislegs dags.",
    "nb": "God morgen. Jeg håper du får en fantastisk dag.",
    "nn": "God morgon. Eg vonar du får ein fin dag.",
    "bg": "Добро утро. Желая ви прекрасен ден.",
    "pl": "Dzień dobry. Życzę wspaniałego dnia.",
    "fr": "Bonjour. Je vous souhaite une merveilleuse journée.",
    "hbs": "Dobro jutro. Želim vam divan dan.",
    "sl": "Dobro jutro. Želim vam čudovit dan.",
    "mk": "Добро утро. Ви посакувам прекрасен ден.",
    "mt": "L-għodwa t-tajba. Nawguralek ġurnata mill-isbaħ.",
    "tr": "Günaydın. Harika bir gün geçirmenizi dilerim.",
    "sq": "Mirëmëngjes. Ju uroj një ditë të mrekullueshme.",
    "ca": "Bon dia. Us desitjo un dia meravellós.",
    "el": "Καλημέρα. Εύχομαι να έχετε μια υπέροχη μέρα.",
    "uk": "Доброго ранку. Бажаю вам чудового дня."
}


def sha256(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(
            stream, "sha256"
        ).hexdigest()


registry = json.loads(REGISTRY.read_text())

models = [
    m for m in registry["models"]
    if m["identity"]["provider"].lower() == "translatelocally"
]

assert len(models) == 31

for path in (ENGINE, HARNESS, INSTALLER):
    assert path.is_file(), path

engine_digest = sha256(ENGINE)

results = []
batch_start = time.monotonic()


def save_report():

    report = {
        "schema": 1,
        "provider": "TranslateLocally",
        "tested_at": datetime.now(timezone.utc).isoformat(),
        "engine_sha256": engine_digest,
        "installer_source_sha256":
            sha256(ROOT / "app/modelinstall.h"),
        "total": len(models),
        "completed": len(results),
        "passed": sum(r["runtime_passed"] for r in results),
        "failed": sum(not r["runtime_passed"] for r in results),
        "seconds": round(time.monotonic() - batch_start, 3),
        "models": results
    }

    temporary = REPORT.with_suffix(".tmp")

    temporary.write_text(
        json.dumps(
            report, indent=2, ensure_ascii=False
        ) + "\n"
    )

    temporary.replace(REPORT)

    return report


for number, model in enumerate(models, 1):

    identity = model["identity"]
    metadata = model.get("catalogue_metadata", {})
    name = identity["name"]
    model_id = model["id"]

    started = time.monotonic()

    result = {
        "id": model_id,
        "archive_sha256": identity["archive_sha256"],
        "engine_sha256": engine_digest,
        "installer_passed": False,
        "runtime_passed": False,
        "device_tested": False
    }

    try:

        assert model["verification"]["archive_verified"]

        assert model["licensing"]["model_license"] == "CC-BY-SA-4.0"

        # Determine the test direction from the audited
        # archive name, corroborated by catalogue metadata.
        match = re.fullmatch(
            r"([a-z]{2,3})-([a-z]{2,3})-(base|tiny)",
            name
        )

        assert match, name

        source, target, quality = match.groups()

        if target == "eng":
            target = "en"

        tags = metadata.get("srcTags") or {}

        if tags:
            assert source in tags, (name, tags)

        if metadata.get("trgTag"):
            assert metadata["trgTag"] == target

        result.update({
            "source": source,
            "target": target,
            "quality": quality,
            "language_tags_missing":
                not tags or not metadata.get("trgTag"),
            "input": SENTENCES[source]
        })

        archive = ARCHIVES / (
            identity["archive_sha256"] + ".tar.gz"
        )

        assert archive.is_file(), archive

        assert archive.stat().st_size == identity["archive_size"]

        assert sha256(archive) == identity["archive_sha256"]

        with tempfile.TemporaryDirectory(
            prefix=model_id + "-",
            dir=WORK
        ) as folder:

            # Isolate each installation from every other
            # model and from real application data.
            temp = Path(folder)

            env = os.environ.copy()
            env["XDG_DATA_HOME"] = str(temp / "data")

            install = subprocess.run(
                [
                    str(INSTALLER),
                    str(archive),
                    source,
                    target
                ],
                env=env,
                capture_output=True,
                timeout=180
            )

            result["installer_exit_code"] = install.returncode

            if install.returncode != 0:
                raise RuntimeError(
                    install.stderr.decode(
                        "utf-8", errors="replace"
                    )
                )

            configs = list(temp.rglob(
                "config.intgemm8bitalpha.yml.bergamot.yml"
            ))

            assert len(configs) == 1

            config = configs[0]

            result["installer_passed"] = True
            result["config_sha256"] = sha256(config)
            result["generated_config"] = config.read_text()

            notices = list(config.parent.glob("catalog-entry.yml"))

            assert len(notices) == 1

            result["embedded_catalogue_entry"] = (
                notices[0].read_text()
            )

            result["embedded_catalogue_sha256"] = (
                sha256(notices[0])
            )

            command = [
                "timeout", "180",
                "qemu-aarch64",
                "-L", str(RUNTIME),
                "-E", "LD_LIBRARY_PATH=/lib64",
                str(HARNESS),
                str(ENGINE),
                str(config),
                SENTENCES[source]
            ]

            process = subprocess.run(
                command,
                capture_output=True,
                timeout=195
            )

            output = process.stdout.decode("utf-8").strip()

            result["output"] = output
            result["exit_code"] = process.returncode

            result["runtime_passed"] = (
                process.returncode == 0
                and bool(output)
                and output != SENTENCES[source]
                and "\ufffd" not in output
            )

            if not result["runtime_passed"]:

                result["error"] = process.stderr.decode(
                    "utf-8", errors="replace"
                )[-4000:]

    except Exception as exc:

        result["error"] = str(exc)

    result["seconds"] = round(
        time.monotonic() - started, 3
    )

    results.append(result)

    status = "PASS" if result["runtime_passed"] else "FAIL"

    print(
        f"[{number:02d}/31] {status}: "
        f"{model_id} | {result['seconds']:.2f}s",
        flush=True
    )

    print(
        "  " + result.get(
            "output", result.get("error", "")
        ),
        flush=True
    )

    report = save_report()


print("\n=== TRANSLATELOCALLY COMPATIBILITY ===")

print("Models:", len(results))

print("Installer passed:", sum(
    r["installer_passed"] for r in results
))

print("Runtime passed:", report["passed"])
print("Failed:", report["failed"])
print("Total seconds:", report["seconds"])
print("Report:", REPORT)

raise SystemExit(0 if report["failed"] == 0 else 1)
