#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
from datetime import datetime, timezone
import hashlib
import subprocess
import json
import time
import shutil

ROOT = Path(__file__).resolve().parents[1]

REGISTRY = ROOT / "licensing/translation-approvals.json"
RUNTIME = ROOT / ".build/qemu-runtime"
HARNESS = ROOT / ".build/tests/bergamot-runtime-test"

ENGINE = (
    ROOT / ".build/package-ui"
    / "harbour-across-0.3.0/libacross-engine.so"
)

MODELS = ROOT / ".build/mozilla-runtime-tests"

REPORT = (
    ROOT / "licensing/evidence/translation-models"
    / "mozilla/runtime-compatibility.json"
)

LOGS = ROOT / ".build/mozilla-runtime-results"

LOGS.mkdir(parents=True, exist_ok=True)

SENTENCES = {
    "en": "Good morning. I hope you have a wonderful day.",
    "az": "Sabahınız xeyir. Sizə gözəl bir gün arzulayıram.",
    "bn": "সুপ্রভাত। আপনার দিনটি সুন্দর হোক।",
    "da": "Godmorgen. Jeg håber, du får en dejlig dag.",
    "el": "Καλημέρα. Ελπίζω να έχετε μια υπέροχη μέρα.",
    "fa": "صبح بخیر. امیدوارم روز خوبی داشته باشید.",
    "gu": "સુપ્રભાત. તમારો દિવસ સુંદર રહે.",
    "he": "בוקר טוב. אני מקווה שיהיה לך יום נפלא.",
    "hi": "सुप्रभात। आशा है कि आपका दिन अच्छा हो।",
    "hu": "Jó reggelt! Remélem, csodálatos napod lesz.",
    "id": "Selamat pagi. Semoga hari Anda menyenangkan.",
    "kn": "ಶುಭೋದಯ. ನಿಮ್ಮ ದಿನ ಚೆನ್ನಾಗಿರಲಿ.",
    "lt": "Labas rytas. Linkiu jums nuostabios dienos.",
    "lv": "Labrīt! Novēlu jums brīnišķīgu dienu.",
    "ml": "സുപ്രഭാതം. നിങ്ങൾക്ക് ഒരു നല്ല ദിവസം ആശംസിക്കുന്നു.",
    "ms": "Selamat pagi. Semoga hari anda menyenangkan.",
    "nb": "God morgen. Jeg håper du får en fantastisk dag.",
    "ro": "Bună dimineața. Sper să ai o zi minunată.",
    "ru": "Доброе утро. Желаю вам прекрасного дня.",
    "sk": "Dobré ráno. Prajem vám krásny deň.",
    "sq": "Mirëmëngjes. Ju uroj një ditë të mrekullueshme.",
    "sv": "God morgon. Jag hoppas att du får en underbar dag.",
    "ta": "காலை வணக்கம். உங்கள் நாள் இனிமையாக அமையட்டும்.",
    "te": "శుభోదయం. మీ రోజు అద్భుతంగా ఉండాలని కోరుకుంటున్నాను.",
    "tr": "Günaydın. Harika bir gün geçirmenizi dilerim.",
    "uk": "Доброго ранку. Бажаю вам чудового дня.",
    "vi": "Chào buổi sáng. Chúc bạn một ngày tuyệt vời."
}

def sha256(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()

registry = json.loads(REGISTRY.read_text())

models = [
    m for m in registry["models"]
    if m["identity"]["provider"].lower() == "mozilla"
]

assert len(models) == 43
assert ENGINE.is_file()
assert HARNESS.is_file()
assert RUNTIME.is_dir()
assert shutil.which("qemu-aarch64")

engine_digest = sha256(ENGINE)

results = []

print("Engine SHA256:", engine_digest)
print("Mozilla models:", len(models))
print()

batch_start = time.monotonic()

for number, model in enumerate(models, 1):

    identity = model["identity"]
    model_id = model["id"]
    source = identity["source"]
    target = identity["target"]

    config = (
        MODELS / model_id
        / "config.intgemm8bitalpha.yml.bergamot.yml"
    )

    sentence = SENTENCES[source]
    memory_file = LOGS / (model_id + ".memory")

    if memory_file.exists():
        memory_file.unlink()

    command = [
        "timeout", "180",
        "qemu-aarch64",
        "-L", str(RUNTIME),
        "-E", "LD_LIBRARY_PATH=/lib64",
        str(HARNESS),
        str(ENGINE),
        str(config),
        sentence
    ]

    if Path("/usr/bin/time").is_file():
        command = [
            "/usr/bin/time",
            "-f", "%M",
            "-o", str(memory_file)
        ] + command

    started = time.monotonic()

    result = {
        "id": model_id,
        "source": source,
        "target": target,
        "identity_sha256": model.get("identity_sha256"),
        "input": sentence,
        "engine_sha256": engine_digest,
        "config_sha256": sha256(config),
        "environment": "QEMU AArch64 / Sailfish SDK 5.1.0.11",
        "device_tested": False,
        "runtime_passed": False
    }

    try:
        process = subprocess.run(
            command,
            capture_output=True,
            timeout=195
        )

        result["exit_code"] = process.returncode

        output = process.stdout.decode("utf-8").strip()
        errors = process.stderr.decode(
            "utf-8", errors="replace"
        )

        result["output"] = output

        result["runtime_passed"] = (
            process.returncode == 0
            and bool(output)
            and output != sentence
            and "\ufffd" not in output
        )

        (LOGS / (model_id + ".stderr")).write_text(errors)

        if not result["runtime_passed"]:
            result["error"] = errors[-2000:]

    except Exception as exc:
        result["error"] = str(exc)

    result["seconds"] = round(
        time.monotonic() - started, 3
    )

    if memory_file.is_file():
        try:
            result["peak_rss_kib"] = int(
                memory_file.read_text().strip()
            )
        except ValueError:
            pass

    results.append(result)

    status = "PASS" if result["runtime_passed"] else "FAIL"

    print(
        f"[{number:02d}/43] {status}: "
        f"{model_id} | {result['seconds']:.2f}s",
        flush=True
    )

    print(
        "  " + result.get(
            "output", result.get("error", "")
        ),
        flush=True
    )

    report = {
        "schema": 1,
        "engine_sha256": engine_digest,
        "tested_at": datetime.now(timezone.utc).isoformat(),
        "total": 43,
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

print()
print("=== MOZILLA RUNTIME COMPATIBILITY ===")
print("Models:", len(results))
print("Passed:", report["passed"])
print("Failed:", report["failed"])
print("Total seconds:", report["seconds"])
print("Report:", REPORT)

raise SystemExit(0 if report["failed"] == 0 else 1)
