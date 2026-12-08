#!/usr/bin/env python3
"""Regression tests for the Across voice archive installer."""

import hashlib
import io
import json
import os
import subprocess
import tarfile
import tempfile

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BIN = ROOT / ".build/tests/voice-install-test"

ID = "vits-piper-test_TEST-medium"

REVISION = "ed530aa113046142eb5115cf2fc9157854d0ffe1"

FILES = {
    "test.onnx": b"synthetic model fixture",
    "tokens.txt": b"a 1\nb 2\n",
    "MODEL_CARD": b"Synthetic test fixture\n",
    "LICENSING.md": b"Internal testing only\n",
}


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def fixture():
    files = dict(FILES)

    manifest = {
        "schema": 1,
        "id": ID,
        "engine": "sherpa-onnx-vits",
        "phonemization": {
            "mode": "shared-espeak-ng",
            "source_revision": REVISION,
        },
        "distribution": "development",
        "files": [
            {
                "name": name,
                "size": len(data),
                "sha256": sha256(data),
            }
            for name, data in files.items()
        ],
    }

    return files, manifest


def make_archive(path, files, manifest,
                 extra=None, include_manifest=True):

    with tarfile.open(path, "w:bz2") as tar:

        def add(name, data):
            entry = tarfile.TarInfo(name)
            entry.size = len(data)
            entry.mode = 0o644
            tar.addfile(entry, io.BytesIO(data))

        for name, data in files.items():
            add(ID + "/" + name, data)

        if include_manifest:
            add(
                ID + "/across-voice.json",
                json.dumps(manifest).encode()
            )

        if extra == "symlink":
            entry = tarfile.TarInfo(ID + "/unsafe-link")
            entry.type = tarfile.SYMTYPE
            entry.linkname = "/etc/passwd"
            tar.addfile(entry)

        elif extra == "hardlink":
            entry = tarfile.TarInfo(ID + "/unsafe-link")
            entry.type = tarfile.LNKTYPE
            entry.linkname = ID + "/test.onnx"
            tar.addfile(entry)

        elif extra == "traversal":
            add(ID + "/../escaped", b"unsafe")

        elif extra == "absolute":
            add("/unsafe-across-test", b"unsafe")

        elif extra == "duplicate":
            add(ID + "/tokens.txt", b"duplicate")


def change_hash(manifest, name):
    for entry in manifest["files"]:
        if entry["name"] == name:
            entry["sha256"] = "0" * 64


def run_tests():
    passed = 0
    failed = 0

    env = dict(os.environ)
    env.pop("ACROSS_TEST_SHARED_ESPEAK", None)

    cases = [
        ("valid-shared-pack", "accept"),
        ("incorrect-model-hash", "reject"),
        ("incorrect-tokens-hash", "reject"),
        ("incorrect-file-size", "reject"),
        ("incorrect-data-revision", "reject"),
        ("incorrect-manifest-id", "reject"),
        ("unsupported-engine", "reject"),
        ("unsupported-schema", "reject"),
        ("unsupported-phonemization", "reject"),
        ("missing-manifest-entry", "reject"),
        ("unexpected-file", "reject"),
        ("duplicate-manifest-entry", "reject"),
        ("missing-model", "reject"),
        ("missing-tokens", "reject"),
        ("missing-model-card", "reject"),
        ("missing-licensing", "reject"),
        ("missing-manifest", "reject"),
        ("symbolic-link", "reject"),
        ("hard-link", "reject"),
        ("path-traversal", "reject"),
        ("absolute-path", "reject"),
        ("duplicate-archive-entry", "reject"),
        ("cancelled-installation", "reject"),
    ]

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)

        for name, expected in cases:
            files, manifest = fixture()
            extra = None
            include_manifest = True

            if name == "incorrect-model-hash":
                change_hash(manifest, "test.onnx")

            elif name == "incorrect-tokens-hash":
                change_hash(manifest, "tokens.txt")

            elif name == "incorrect-file-size":
                manifest["files"][0]["size"] += 1

            elif name == "incorrect-data-revision":
                manifest["phonemization"][
                    "source_revision"
                ] = "0" * 40

            elif name == "incorrect-manifest-id":
                manifest["id"] = "wrong-id"

            elif name == "unsupported-engine":
                manifest["engine"] = "unsupported"

            elif name == "unsupported-schema":
                manifest["schema"] = 999

            elif name == "unsupported-phonemization":
                manifest["phonemization"]["mode"] = "unknown"

            elif name == "missing-manifest-entry":
                manifest["files"].pop()

            elif name == "unexpected-file":
                files["unexpected.txt"] = b"unexpected"

            elif name == "duplicate-manifest-entry":
                manifest["files"].append(
                    dict(manifest["files"][0])
                )

            elif name == "missing-model":
                del files["test.onnx"]

            elif name == "missing-tokens":
                del files["tokens.txt"]

            elif name == "missing-model-card":
                del files["MODEL_CARD"]

            elif name == "missing-licensing":
                del files["LICENSING.md"]

            elif name == "missing-manifest":
                include_manifest = False

            elif name == "symbolic-link":
                extra = "symlink"

            elif name == "hard-link":
                extra = "hardlink"

            elif name == "path-traversal":
                extra = "traversal"

            elif name == "absolute-path":
                extra = "absolute"

            elif name == "duplicate-archive-entry":
                extra = "duplicate"

            archive = root / (name + ".tar.bz2")
            destination = root / name

            make_archive(
                archive, files, manifest,
                extra, include_manifest
            )

            command = [
                str(BIN),
                str(archive),
                str(destination),
                ID,
                expected,
            ]

            if name == "cancelled-installation":
                command.append("cancel")

            result = subprocess.run(
                command,
                capture_output=True,
                text=True,
                env=env,
                timeout=30,
            )

            valid = result.returncode == 0

            if expected == "reject":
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
                failed += 1
                print("FAIL:", name)
                print(result.stdout)
                print(result.stderr)

    print("\n=== RESULTS ===")
    print("Passed:", passed)
    print("Failed:", failed)
    print("Total:", passed + failed)

    return int(failed != 0)


if __name__ == "__main__":
    raise SystemExit(run_tests())
