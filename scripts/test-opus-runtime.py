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
    / "opus-mt/runtime-compatibility.json"
)

REPORT.parent.mkdir(parents=True, exist_ok=True)

WORK = ROOT / ".build/opus-runtime-tests"
WORK.mkdir(parents=True, exist_ok=True)

CODES = {
    "eng": "en",
    "fin": "fi",
    "swe": "sv",
    "ukr": "uk",
    "dan": "da",
    "nob": "nb",
    "nor": "nb",
    "tur": "tr",
    "bul": "bg",
    "hun": "hu",
    "ron": "ro",
    "deu": "de",
    "lit": "lt",
    "pol": "pl",
    "fra": "fr",
    "spa": "es",
    "ces": "cs",
    "slk": "sk"
}

SENTENCES = {
    "en": "Good morning. I hope you have a wonderful day.",
    "fi": "Hyvää huomenta. Toivotan sinulle ihanaa päivää.",
    "sv": "God morgon. Jag hoppas att du får en underbar dag.",
    "uk": "Доброго ранку. Бажаю вам чудового дня.",
    "da": "Godmorgen. Jeg håber, du får en dejlig dag.",
    "nb": "God morgen. Jeg håper du får en fantastisk dag.",
    "tr": "Günaydın. Harika bir gün geçirmenizi dilerim.",
    "bg": "Добро утро. Желая ви прекрасен ден.",
    "hu": "Jó reggelt! Remélem, csodálatos napod lesz.",
    "ro": "Bună dimineața. Sper să ai o zi minunată.",
    "de": "Guten Morgen. Ich wünsche Ihnen einen schönen Tag.",
    "lt": "Labas rytas. Linkiu jums nuostabios dienos.",
    "pl": "Dzień dobry. Życzę wspaniałego dnia.",
    "fr": "Bonjour. Je vous souhaite une merveilleuse journée.",
    "es": "Buenos días. Espero que tenga un día maravilloso.",
    "cs": "Dobré ráno. Přeji vám krásný den.",
    "sk": "Dobré ráno. Prajem vám krásny deň."
}


def sha256(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(
            stream, "sha256"
        ).hexdigest()


registry = json.loads(REGISTRY.read_text())

models = [
    m for m in registry["models"]
    if m["identity"]["provider"].lower() == "opus-mt"
]

assert len(models) == 28

engine_digest = sha256(ENGINE)
installer_digest = sha256(ROOT / "app/modelinstall.h")

tasks = []

for model in models:

    identity = model["identity"]
    metadata = model.get("catalogue_metadata", {})

    name = identity["name"]

    src, trg, quality = name.rsplit("-", 2)

    assert quality == "tiny"

    tags = metadata.get("srcTags") or {}

    if tags:
        source_codes = list(tags)
    else:
        source_codes = [src]

    target_code = metadata.get("trgTag") or trg

    for raw_source in source_codes:

        tasks.append((
            model,
            raw_source,
            target_code,
            CODES[raw_source],
            CODES[target_code]
        ))

assert len(tasks) == 31

results = []
batch_start = time.monotonic()


def save_report():

    archive_passes = 0

    for model in models:

        rows = [
            r for r in results
            if r["id"] == model["id"]
        ]

        expected = sum(
            task[0]["id"] == model["id"]
            for task in tasks
        )

        if len(rows) == expected and all(
            r["runtime_passed"] for r in rows
        ):
            archive_passes += 1

    report = {
        "schema": 1,
        "provider": "OPUS-MT",
        "tested_at": datetime.now(timezone.utc).isoformat(),
        "engine_sha256": engine_digest,
        "installer_source_sha256": installer_digest,
        "total_archives": 28,
        "total_directions": 31,
        "completed": len(results),
        "archives_passed": archive_passes,
        "installer_passed": sum(
            r["installer_passed"] for r in results
        ),
        "passed": sum(
            r["runtime_passed"] for r in results
        ),
        "failed": sum(
            not r["runtime_passed"] for r in results
        ),
        "seconds": round(
            time.monotonic() - batch_start, 3
        ),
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


for number, task in enumerate(tasks, 1):

    model, raw_source, raw_target, source, target = task

    identity = model["identity"]
    model_id = model["id"]

    started = time.monotonic()

    result = {
        "id": model_id,
        "source": source,
        "target": target,
        "upstream_source": raw_source,
        "upstream_target": raw_target,
        "input": SENTENCES[source],
        "archive_sha256": identity["archive_sha256"],
        "engine_sha256": engine_digest,
        "installer_passed": False,
        "runtime_passed": False,
        "device_tested": False
    }

    try:

        assert model["verification"]["archive_verified"]

        assert (
            model["licensing"]["model_license"]
            == "CC-BY-SA-4.0"
        )

        archive = ARCHIVES / (
            identity["archive_sha256"] + ".tar.gz"
        )

        assert archive.is_file()
        assert archive.stat().st_size == identity["archive_size"]
        assert sha256(archive) == identity["archive_sha256"]

        with tempfile.TemporaryDirectory(
            prefix=model_id + "-",
            dir=WORK
        ) as folder:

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

            if install.returncode:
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
            config_text = config.read_text()

            result["generated_config"] = config_text
            result["config_sha256"] = sha256(config)

            assert "gemm-precision: int8\n" in config_text
            assert "vocabs: [vocab.src.spm, vocab.trg.spm]" in config_text

            result["has_shortlist"] = (
                "shortlist:" in config_text
            )

            result["installer_passed"] = True

            notice = config.parent / "catalog-entry.yml"

            result["embedded_catalogue_entry"] = notice.read_text()
            result["embedded_catalogue_sha256"] = sha256(notice)

            info = config.parent / "model_info.json"

            if info.is_file():

                raw_info = info.read_text(
                    encoding="utf-8", errors="replace"
                )

                result["upstream_model_info_sha256"] = (
                    sha256(info)
                )

                try:
                    result["upstream_model_info"] = (
                        json.loads(raw_info)
                    )

                    result["upstream_model_info_valid"] = True

                except json.JSONDecodeError as exc:

                    result["upstream_model_info_valid"] = False

                    result["upstream_model_info_raw"] = raw_info

                    result["upstream_model_info_warning"] = str(exc)

                    print(
                        "  WARNING: Malformed upstream model_info.json",
                        flush=True
                    )

            process = subprocess.run(
                [
                    "timeout", "180",
                    "qemu-aarch64",
                    "-L", str(RUNTIME),
                    "-E", "LD_LIBRARY_PATH=/lib64",
                    str(HARNESS),
                    str(ENGINE),
                    str(config),
                    SENTENCES[source]
                ],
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

    status = (
        "PASS" if result["runtime_passed"] else "FAIL"
    )

    print(
        f"[{number:02d}/31] {status}: "
        f"{model_id} ({source}->{target}) | "
        f"{result['seconds']:.2f}s",
        flush=True
    )

    print(
        "  " + result.get(
            "output", result.get("error", "")
        ),
        flush=True
    )

    report = save_report()


print("\n=== OPUS-MT COMPATIBILITY ===")
print("Archives:", report["total_archives"])
print("Archives passed:", report["archives_passed"])
print("Directions:", report["total_directions"])
print("Installer passed:", report["installer_passed"])
print("Runtime passed:", report["passed"])
print("Failed:", report["failed"])
print("Total seconds:", report["seconds"])
print("Report:", REPORT)

raise SystemExit(0 if report["failed"] == 0 else 1)
