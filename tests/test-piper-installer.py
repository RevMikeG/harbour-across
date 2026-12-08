#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
import hashlib
import io
import json
import subprocess
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parents[1]

BIN = ROOT / ".build/tests/voice-install-test"

ID = "piper-en_GB-installer-test"

REVISION = "212928b394a96e8fd2096616bfd54e17845c48f6"


def fixture():

    config = {
        "phoneme_type": "espeak",
        "espeak": {"voice": "en-gb"},
        "audio": {"sample_rate": 22050},
        "phoneme_id_map": {
            "_": [0],
            "^": [1],
            "$": [2],
            "a": [3]
        }
    }

    return config


cases = [
    ("explicit-espeak", "accept"),
    ("legacy-missing-type", "accept"),
    ("null-phoneme-type", "reject"),
    ("empty-phoneme-type", "reject"),
    ("numeric-phoneme-type", "reject"),
    ("text-phoneme-type", "reject"),
    ("pinyin-phoneme-type", "reject"),
    ("japanese-phoneme-type", "reject"),
    ("missing-espeak-voice", "reject"),
    ("unsafe-espeak-voice", "reject"),
    ("empty-phoneme-map", "reject"),
    ("missing-phoneme-map", "reject"),
    ("invalid-sample-rate", "reject"),
    ("missing-sample-rate", "reject"),
    ("missing-config", "reject"),
    ("invalid-config-json", "reject"),
    ("incorrect-config-hash", "reject"),
    ("incorrect-model-hash", "reject"),
    ("incorrect-data-revision", "reject"),
    ("unexpected-file", "reject"),
    ("symbolic-link", "reject"),
    ("path-traversal", "reject"),
    ("missing-manifest", "reject"),
    ("cancelled", "reject")
]


def run():

    passed = 0

    with tempfile.TemporaryDirectory() as tmp:

        root = Path(tmp)

        for name, expectation in cases:

            config = fixture()

            if name == "legacy-missing-type":
                del config["phoneme_type"]

            elif name == "null-phoneme-type":
                config["phoneme_type"] = None

            elif name == "empty-phoneme-type":
                config["phoneme_type"] = ""

            elif name == "numeric-phoneme-type":
                config["phoneme_type"] = 0

            elif name.endswith("-phoneme-type"):
                if name.split("-")[0] in (
                    "text", "pinyin", "japanese"
                ):
                    config["phoneme_type"] = (
                        name.split("-")[0]
                    )

            elif name == "missing-espeak-voice":
                del config["espeak"]["voice"]

            elif name == "unsafe-espeak-voice":
                config["espeak"]["voice"] = "../unsafe"

            elif name == "empty-phoneme-map":
                config["phoneme_id_map"] = {}

            elif name == "missing-phoneme-map":
                del config["phoneme_id_map"]

            elif name == "invalid-sample-rate":
                config["audio"]["sample_rate"] = 999999

            elif name == "missing-sample-rate":
                del config["audio"]["sample_rate"]

            files = {
                "model.onnx": b"synthetic test model",
                "model.onnx.json": json.dumps(
                    config
                ).encode(),
                "MODEL_CARD": b"Test model",
                "LICENSING.md": b"Test fixture only"
            }

            if name == "missing-config":
                del files["model.onnx.json"]

            elif name == "invalid-config-json":
                files["model.onnx.json"] = b"{invalid"

            manifest = {
                "schema": 1,
                "id": ID,
                "engine": "piper-vits",
                "distribution": "development",
                "phonemization": {
                    "mode": "piper-shared-espeak-ng",
                    "source_revision": REVISION
                },
                "files": [
                    {
                        "name": filename,
                        "size": len(data),
                        "sha256": hashlib.sha256(
                            data
                        ).hexdigest()
                    }
                    for filename, data in files.items()
                ]
            }

            if name == "incorrect-data-revision":
                manifest["phonemization"][
                    "source_revision"
                ] = "0" * 40

            if name in (
                "incorrect-config-hash",
                "incorrect-model-hash"
            ):

                target = (
                    "model.onnx.json"
                    if name == "incorrect-config-hash"
                    else "model.onnx"
                )

                for item in manifest["files"]:
                    if item["name"] == target:
                        item["sha256"] = "0" * 64

            if name != "missing-manifest":

                files["across-voice.json"] = (
                    json.dumps(manifest).encode()
                )

            if name == "unexpected-file":
                files["unexpected.txt"] = b"unexpected"

            archive = root / (name + ".tar.bz2")

            with tarfile.open(
                archive, "w:bz2"
            ) as tar:

                for filename, data in files.items():

                    entry = tarfile.TarInfo(
                        ID + "/" + filename
                    )

                    entry.size = len(data)

                    tar.addfile(
                        entry,
                        io.BytesIO(data)
                    )

                if name == "symbolic-link":

                    entry = tarfile.TarInfo(
                        ID + "/unsafe"
                    )

                    entry.type = tarfile.SYMTYPE
                    entry.linkname = "/etc/passwd"

                    tar.addfile(entry)

                if name == "path-traversal":

                    entry = tarfile.TarInfo(
                        ID + "/../escaped"
                    )

                    entry.size = 1

                    tar.addfile(
                        entry, io.BytesIO(b"x")
                    )

            destination = root / name

            command = [
                str(BIN),
                str(archive),
                str(destination),
                ID,
                expectation
            ]

            if name == "cancelled":
                command.append("cancel")

            result = subprocess.run(
                command,
                capture_output=True,
                text=True,
                timeout=30
            )

            valid = result.returncode == 0

            if expectation == "reject":
                valid = valid and not (
                    destination / ID
                ).exists()

                if destination.exists():
                    valid = valid and not any(
                        destination.iterdir()
                    )

            if valid:
                passed += 1
                print("PASS:", name)

            else:
                print("FAIL:", name)
                print(result.stdout)
                print(result.stderr)

    print("\n=== PIPER INSTALLER RESULTS ===")
    print("Passed:", passed)
    print("Total:", len(cases))

    return int(passed != len(cases))


if __name__ == "__main__":
    raise SystemExit(run())
