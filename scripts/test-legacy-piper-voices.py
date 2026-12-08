#!/usr/bin/env python3

from pathlib import Path
import hashlib
import json
import subprocess

ROOT = Path(__file__).resolve().parents[1]

BUILD = ROOT / ".build/piper-native"

DATA = (
    BUILD / "espeak_ng-install/share/espeak-ng-data"
)

OUTPUT = ROOT / ".build/legacy-piper-tests"
OUTPUT.mkdir(parents=True, exist_ok=True)

REGISTRY = ROOT / "licensing/piper-approvals.json"

SENTENCES = {
    "ca": "Bon dia. Benvinguts a Across.",
    "en": "Welcome to Across. Translation works offline.",
    "es": "Buenos días. Bienvenidos a Across.",
    "kk": "Сәлеметсіз бе. Бүгін күн жақсы.",
    "ne": "नमस्कार। आज मौसम राम्रो छ।",
    "nl": "Goedemorgen. Welkom bij Across.",
    "sv": "God morgon. Välkommen till Across.",
    "uk": "Доброго ранку. Ласкаво просимо."
}

registry = json.loads(REGISTRY.read_text())

results = []

for voice in registry["voices"]:

    if voice["phoneme_type"] != "unknown":
        continue

    voice_id = voice["id"]

    print("\n===", voice_id, "===", flush=True)

    model = (
        ROOT / ".build/voice-audit/batch"
        / voice["legacy_id"] / "piper.onnx"
    )

    config = ROOT / voice["evidence"]["configuration"]

    log = OUTPUT / (voice_id + ".log")
    audio = OUTPUT / (voice_id + ".wav")

    language = voice_id.split("-")[1].split("_")[0]

    result = {
        "id": voice_id,
        "passed": False,
        "phoneme_type": "espeak",
        "phoneme_type_inferred": True
    }

    try:
        settings = json.loads(config.read_text())

        assert "phoneme_type" not in settings
        assert settings["espeak"]["voice"]
        assert settings["phoneme_id_map"]

        with model.open("rb") as f:
            digest = hashlib.file_digest(
                f, "sha256"
            ).hexdigest()

        assert digest == voice["upstream"]["model_sha256"]

        digest = hashlib.sha256(
            config.read_bytes()
        ).hexdigest()

        assert digest == voice["upstream"]["config_sha256"]

        with log.open("w") as f:
            process = subprocess.run([
                str(BUILD / "native-test"),
                str(model),
                str(config),
                str(DATA),
                str(audio),
                SENTENCES[language]
            ], stdout=f, stderr=subprocess.STDOUT,
               timeout=180)

        output = log.read_text()

        result["passed"] = (
            process.returncode == 0
            and "PASS: Audio generated" in output
            and audio.is_file()
            and audio.stat().st_size > 44
        )

        result["return_code"] = process.returncode

        for line in output.splitlines():
            if line.startswith((
                "Model load seconds:",
                "Synthesis seconds:",
                "Audio duration:",
                "Real-time factor:",
                "Peak amplitude:",
                "Sample rate:"
            )):
                print(line)

        print("PASS" if result["passed"] else "FAIL")

        if not result["passed"]:
            print(output[-2000:])

    except Exception as exc:
        result["error"] = str(exc)
        print("ERROR:", exc)

    results.append(result)

summary = {
    "total": len(results),
    "passed": sum(r["passed"] for r in results),
    "failed": sum(not r["passed"] for r in results),
    "results": results
}

evidence = (
    ROOT / "licensing/evidence/voices/"
    "legacy-piper-synthesis.json"
)

evidence.write_text(
    json.dumps(summary, indent=2) + "\n"
)

print("\n=== FINAL RESULTS ===")
print("Passed:", summary["passed"])
print("Failed:", summary["failed"])

raise SystemExit(1 if summary["failed"] else 0)
