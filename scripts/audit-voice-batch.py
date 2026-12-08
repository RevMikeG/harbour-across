#!/usr/bin/env python3
"""Verify Sherpa voice models against pinned Piper originals."""

import argparse
import hashlib
import json
import re
import subprocess
import sys
import tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
AUDIT = ROOT / ".build/voice-audit"
EVIDENCE = ROOT / "licensing/evidence/voices"

REVISION = "7e394cbe8861b97c4b4bccbae60f2ce57dcd916f"

BASE = (
    "https://huggingface.co/rhasspy/piper-voices/"
    f"resolve/{REVISION}"
)

CREATOR_BATCH = {
    "vits-piper-en_GB-cori-high",
    "vits-piper-en_GB-cori-medium",
    "vits-piper-en_US-bryce-medium",
    "vits-piper-en_US-john-medium",
    "vits-piper-en_US-kristin-medium",
    "vits-piper-en_US-ljspeech-high",
    "vits-piper-en_US-ljspeech-medium",
    "vits-piper-en_US-norman-medium",
}


def digest(path):
    h = hashlib.sha256()

    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1048576), b""):
            h.update(chunk)

    return h.hexdigest()


def download(url, path, expected=None, size=None):
    path.parent.mkdir(parents=True, exist_ok=True)

    if path.exists():
        if (
            (size is None or path.stat().st_size == size)
            and (expected is None or digest(path) == expected)
        ):
            print("Reusing:", path.name, flush=True)
            return

    temporary = path.with_name(path.name + ".part")

    subprocess.run([
        "curl", "--fail", "--location",
        "--retry", "3",
        "--silent", "--show-error",
        "--proto", "=https",
        "--proto-redir", "=https",
        "-o", str(temporary),
        url,
    ], check=True)

    if size is not None:
        if temporary.stat().st_size != size:
            raise ValueError("Download size mismatch")

    if expected is not None:
        if digest(temporary) != expected:
            raise ValueError("Download checksum mismatch")

    temporary.replace(path)


def extract_member(archive, name, destination):
    member = archive.getmember(name)

    if not member.isfile():
        raise ValueError("Unexpected archive member type")

    if member.size > 512 * 1024 * 1024:
        raise ValueError("Archive member exceeds size limit")

    with archive.extractfile(member) as source:
        with destination.open("wb") as target:
            for chunk in iter(
                lambda: source.read(1048576), b""
            ):
                target.write(chunk)


def verify(voice, metadata):
    voice_id = voice["id"]

    match = re.fullmatch(
        r"vits-piper-([a-z]{2,3})_([A-Z]{2})-"
        r"([A-Za-z0-9_-]+)-(x_low|low|medium|high)",
        voice_id
    )

    if not match:
        raise ValueError("Unsupported voice identifier")

    language, region, name, quality = match.groups()
    locale = language + "_" + region

    upstream = f"{language}/{locale}/{name}/{quality}"
    model_name = f"{locale}-{name}-{quality}.onnx"

    upstream_model = upstream + "/" + model_name

    if upstream_model not in metadata:
        raise ValueError("Original Piper model not found")

    model_info = metadata[upstream_model]["lfs"]

    work = AUDIT / "batch" / voice_id
    evidence = EVIDENCE / "batch" / voice_id

    work.mkdir(parents=True, exist_ok=True)
    evidence.mkdir(parents=True, exist_ok=True)

    archive_path = (
        AUDIT / "archives" / (voice_id + ".tar.bz2")
    )

    download(
        voice["url"],
        archive_path,
        voice["sha256"],
        voice["size"]
    )

    piper = work / "piper.onnx"
    sherpa = work / "sherpa.onnx"

    download(
        BASE + "/" + upstream_model,
        piper,
        model_info["sha256"],
        model_info["size"]
    )

    with tarfile.open(archive_path, "r:bz2") as archive:
        extract_member(
            archive,
            voice_id + "/" + model_name,
            sherpa
        )

        extract_member(
            archive,
            voice_id + "/MODEL_CARD",
            evidence / "SHERPA-MODEL_CARD"
        )

        extract_member(
            archive,
            voice_id + "/tokens.txt",
            evidence / "tokens.txt"
        )

        extract_member(
            archive,
            voice_id + "/" + model_name + ".json",
            evidence / "SHERPA-CONFIG.json"
        )

    download(
        BASE + "/" + upstream + "/MODEL_CARD",
        evidence / "PIPER-MODEL_CARD"
    )

    download(
        BASE + "/" + upstream + "/" + model_name + ".json",
        evidence / "PIPER-CONFIG.json"
    )

    report = evidence / "comparison.json"

    subprocess.run([
        sys.executable,
        str(ROOT / "scripts/compare-voice-weights.py"),
        str(piper),
        str(sherpa),
        "--out", str(report),
    ], check=True, stdout=subprocess.DEVNULL)

    result = json.loads(report.read_text())

    verified = all(result.get(k) is True for k in (
        "graph_identical",
        "all_initializers_identical",
        "opsets_identical",
        "ir_version_identical",
    ))

    cards_match = (
        (evidence / "PIPER-MODEL_CARD").read_bytes()
        == (evidence / "SHERPA-MODEL_CARD").read_bytes()
    )

    configs_match = (
        json.loads((evidence / "PIPER-CONFIG.json").read_text())
        == json.loads((evidence / "SHERPA-CONFIG.json").read_text())
    )

    summary = {
        "id": voice_id,
        "upstream_revision": REVISION,
        "upstream_model": upstream_model,
        "archive_sha256": digest(archive_path),
        "piper_sha256": digest(piper),
        "sherpa_sha256": digest(sherpa),
        "weights_verified": verified,
        "model_cards_identical": cards_match,
        "configurations_identical": configs_match,
        "matching_initializers":
            result["matching_initializers"],
        "model_license_approved": False,
        "distribution_approved": False,
    }

    (evidence / "verification.json").write_text(
        json.dumps(summary, indent=2) + "\n"
    )

    return summary


def main():
    parser = argparse.ArgumentParser()

    parser.add_argument(
        "--batch",
        choices=["creator", "priority", "all"],
        default="creator"
    )

    args = parser.parse_args()

    catalogue = json.loads(
        (ROOT / "assets/tts-voices.json").read_text()
    )["voices"]

    approvals = json.loads(
        (ROOT / "licensing/voice-approvals.json").read_text()
    )["voices"]

    upstream = json.loads(
        (EVIDENCE / "piper-voices-metadata.json").read_text()
    )

    if upstream["sha"] != REVISION:
        raise SystemExit("Upstream metadata revision mismatch")

    metadata = {
        f["rfilename"]: f
        for f in upstream["siblings"]
    }

    if args.batch == "creator":
        selected = CREATOR_BATCH

    elif args.batch == "priority":
        selected = {
            v["id"] for v in approvals
            if v.get("priority_candidate") is True
        }

    else:
        selected = {v["id"] for v in catalogue}

    voices = [
        v for v in catalogue if v["id"] in selected
    ]

    results = []

    for number, voice in enumerate(voices, 1):
        print(
            f"\n=== {number}/{len(voices)} "
            f'{voice["id"]} ===',
            flush=True
        )

        try:
            result = verify(voice, metadata)
            results.append(result)

            print("Weights verified:",
                  result["weights_verified"])
            print("Model cards identical:",
                  result["model_cards_identical"])
            print("Configurations identical:",
                  result["configurations_identical"])
            print("Matching initializers:",
                  result["matching_initializers"])

        except Exception as error:
            print("ERROR:", error, flush=True)

            results.append({
                "id": voice["id"],
                "weights_verified": False,
                "error": str(error)
            })

    output = EVIDENCE / f"batch-{args.batch}-results.json"

    output.write_text(
        json.dumps(results, indent=2) + "\n"
    )

    print("\n=== BATCH RESULTS ===")
    print("Total:", len(results))
    print("Weights verified:", sum(
        r.get("weights_verified", False)
        for r in results
    ))
    print("Cards identical:", sum(
        r.get("model_cards_identical", False)
        for r in results
    ))
    print("Configurations identical:", sum(
        r.get("configurations_identical", False)
        for r in results
    ))
    print("Errors:", sum(
        "error" in r for r in results
    ))
    print("Results:", output)


if __name__ == "__main__":
    main()
