#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

"""Build deterministic, verified Across Piper development packs."""

from pathlib import Path
import argparse
import hashlib
import io
import json
import re
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parents[1]

REGISTRY = ROOT / "licensing/piper-approvals.json"

OUTPUT = ROOT / ".build/piper-distribution-packs"

REVISION = "212928b394a96e8fd2096616bfd54e17845c48f6"

CREATOR_MODELS = {
    "piper-en_GB-cori-high": "cori-high",
    "piper-en_GB-cori-original-medium": "cori-med",
    "piper-en_US-kristin-medium": "kristin",
    "piper-en_US-norman-medium": "norman",
    "piper-en_US-ljspeech-medium": "lj-med",
    "piper-en_US-ljspeech-high": "ljspeech",
    "piper-en_US-bryce-medium": "bryce",
    "piper-en_US-john-medium": "john"
}


def sha256(path):
    with path.open("rb") as f:
        return hashlib.file_digest(
            f, "sha256"
        ).hexdigest()


def verify(path, expected):
    if not path.is_file() or path.is_symlink():
        raise ValueError(f"Invalid source: {path}")

    actual = sha256(path)

    if actual != expected:
        raise ValueError(
            f"Checksum mismatch: {path}"
        )


def json_bytes(value):
    return (
        json.dumps(
            value,
            indent=2,
            ensure_ascii=False,
            sort_keys=True
        ) + "\n"
    ).encode("utf-8")


def build(voice):

    voice_id = voice["id"]

    if not re.fullmatch(
        r"[A-Za-z0-9_-]{1,160}", voice_id
    ):
        raise ValueError("Invalid voice identifier")

    upstream = voice["upstream"]
    creator = voice.get("creator_source")

    if creator and creator.get(
        "configuration_preferred"
    ):

        name = CREATOR_MODELS[voice_id]

        model = (
            ROOT / ".build/voice-audit/creator-originals"
            / (name + ".onnx")
        )

        config = ROOT / creator["config_evidence"]

        model_hash = creator["model_sha256"]
        config_hash = creator["config_sha256"]

        source = {
            "type": "creator-original",
            "creator": creator["creator"],
            "model_url": creator["model_url"],
            "config_url": creator["config_url"],
            "model_sha256": model_hash,
            "config_sha256": config_hash
        }

    else:

        model = (
            ROOT / ".build/voice-audit/batch"
            / voice["legacy_id"] / "piper.onnx"
        )

        config = (
            ROOT / voice["evidence"]["configuration"]
        )

        model_hash = upstream["model_sha256"]
        config_hash = upstream["config_sha256"]

        source = {
            "type": "pinned-upstream",
            "repository": upstream["repository"],
            "revision": upstream["revision"],
            "model": upstream["model"],
            "model_sha256": model_hash,
            "config_sha256": config_hash
        }

    verify(model, model_hash)
    verify(config, config_hash)

    settings = json.loads(config.read_text())

    if settings.get("phoneme_type", "espeak") != "espeak":
        raise ValueError(
            "Unsupported phonemization format"
        )

    if not settings.get("phoneme_id_map"):
        raise ValueError("Missing phoneme map")

    espeak_voice = settings.get(
        "espeak", {}
    ).get("voice", "")

    if not re.fullmatch(
        r"[A-Za-z0-9_+.-]{1,80}", espeak_voice
    ):
        raise ValueError("Invalid eSpeak voice")

    rate = settings.get(
        "audio", {}
    ).get("sample_rate", 0)

    if type(rate) is not int or not 8000 <= rate <= 192000:
        raise ValueError("Invalid sample rate")

    licensing = voice["licensing"]

    declaration = licensing.get(
        "creator_declared_license"
    ) or "Unresolved"

    review = (
        "# Voice licensing\n\n"
        f"Voice: {voice_id}\n\n"
        f"Creator: {licensing.get('creator') or 'Unresolved'}\n\n"
        f"Recorded creator declaration: {declaration}\n\n"
        "This is a private development pack.\n"
        "Public redistribution has not been approved.\n\n"
        "## Evidence sources\n\n"
        + "\n".join(
            "- " + url
            for url in licensing.get(
                "evidence_urls", []
            )
        )
        + "\n"
    )

    card = (
        "# Across voice model\n\n"
        f"Identifier: {voice_id}\n"
        "Engine: Piper VITS\n"
        f"Sample rate: {rate}\n"
        f"eSpeak voice: {espeak_voice}\n"
        f"Source type: {source['type']}\n\n"
        "See PROVENANCE.json and LICENSING.md.\n"
    )

    payload = {
        "model.onnx": model,
        "model.onnx.json": config
    }

    documents = {
        "MODEL_CARD": card.encode("utf-8"),
        "LICENSING.md": review.encode("utf-8"),
        "PROVENANCE.json": json_bytes(source)
    }

    # Preserve the pinned upstream model card when applicable.
    card_path = voice["evidence"].get("model_card")

    if card_path:
        path = ROOT / card_path

        verify(
            path,
            upstream["model_card_sha256"]
        )

        documents["UPSTREAM_MODEL_CARD"] = (
            path.read_bytes()
        )

    files = []

    for name, path in payload.items():
        files.append({
            "name": name,
            "size": path.stat().st_size,
            "sha256": sha256(path)
        })

    for name, data in documents.items():
        files.append({
            "name": name,
            "size": len(data),
            "sha256": hashlib.sha256(data).hexdigest()
        })

    manifest = {
        "schema": 1,
        "id": voice_id,
        "engine": "piper-vits",
        "distribution": "development",
        "phonemization": {
            "mode": "piper-shared-espeak-ng",
            "source_revision": REVISION
        },
        "upstream": source,
        "files": sorted(
            files,
            key=lambda item: item["name"]
        )
    }

    documents["across-voice.json"] = (
        json_bytes(manifest)
    )

    total = (
        sum(f["size"] for f in files)
        + len(documents["across-voice.json"])
    )

    if total > 512 * 1024 * 1024:
        raise ValueError(
            "Pack exceeds installer storage limit"
        )

    OUTPUT.mkdir(parents=True, exist_ok=True)

    archive = OUTPUT / (
        voice_id + ".tar.bz2"
    )

    with tempfile.TemporaryDirectory(
        dir=OUTPUT
    ) as tmp:

        candidate = Path(tmp) / archive.name

        with tarfile.open(
            candidate,
            "w:bz2",
            format=tarfile.USTAR_FORMAT
        ) as tar:

            def entry(name, size):
                info = tarfile.TarInfo(
                    voice_id + "/" + name
                )

                info.size = size
                info.mode = 0o644
                info.mtime = 0
                info.uid = 0
                info.gid = 0
                info.uname = ""
                info.gname = ""

                return info

            for name in sorted(
                set(payload) | set(documents)
            ):

                if name in payload:

                    path = payload[name]

                    with path.open("rb") as f:
                        tar.addfile(
                            entry(
                                name,
                                path.stat().st_size
                            ),
                            f
                        )

                else:

                    data = documents[name]

                    tar.addfile(
                        entry(name, len(data)),
                        io.BytesIO(data)
                    )

        # Verify the exact files actually written.
        with tarfile.open(candidate, "r:bz2") as tar:

            members = tar.getmembers()

            expected = {
                voice_id + "/" + name
                for name in set(payload) | set(documents)
            }

            if (
                len(members) != len(expected)
                or {m.name for m in members} != expected
                or not all(m.isfile() for m in members)
            ):
                raise ValueError(
                    "Unexpected archive contents"
                )

            for item in files:

                member = tar.getmember(
                    voice_id + "/" + item["name"]
                )

                if member.size != item["size"]:
                    raise ValueError(
                        "Archived size mismatch"
                    )

                with tar.extractfile(member) as f:
                    digest = hashlib.file_digest(
                        f, "sha256"
                    ).hexdigest()

                if digest != item["sha256"]:
                    raise ValueError(
                        "Archived checksum mismatch"
                    )

            manifest_name = (
                voice_id + "/across-voice.json"
            )

            with tar.extractfile(manifest_name) as f:
                if f.read() != documents["across-voice.json"]:
                    raise ValueError(
                        "Archived manifest mismatch"
                    )

        digest = sha256(candidate)

        if archive.exists():
            if sha256(archive) != digest:
                raise ValueError(
                    "Refusing to replace different archive"
                )
        else:
            candidate.replace(archive)

    archive.with_suffix(
        archive.suffix + ".sha256"
    ).write_text(
        f"{digest}  {archive.name}\n"
    )

    print("PASS:", voice_id)
    print("Archive:", archive)
    print("Size:", archive.stat().st_size)
    print("SHA256:", digest)

    return {
        "id": voice_id,
        "archive": archive.name,
        "sha256": digest,
        "size": archive.stat().st_size,
        "distribution": "development",
        "approved": False
    }


def main():

    parser = argparse.ArgumentParser()

    parser.add_argument("voices", nargs="*")

    parser.add_argument(
        "--creator-batch",
        action="store_true"
    )

    args = parser.parse_args()

    registry = json.loads(
        REGISTRY.read_text()
    )

    voices = {
        voice["id"]: voice
        for voice in registry["voices"]
    }

    selected = (
        list(CREATOR_MODELS)
        if args.creator_batch
        else args.voices
    )

    if not selected:
        parser.error("No voices selected")

    results = []

    for voice_id in dict.fromkeys(selected):
        results.append(
            build(voices[voice_id])
        )

    report = {
        "schema": 1,
        "distribution": "development",
        "voices": results
    }

    (OUTPUT / "pack-results.json").write_bytes(
        json_bytes(report)
    )

    print("\n=== FINAL RESULTS ===")
    print("Verified development packs:", len(results))
    print("Public distribution approvals: 0")


if __name__ == "__main__":
    main()
