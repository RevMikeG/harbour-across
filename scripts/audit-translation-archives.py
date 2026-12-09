#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
from urllib.parse import urlsplit
import hashlib
import json
import re
import subprocess
import tarfile

ROOT = Path(__file__).resolve().parents[1]

CATALOGUES = ROOT / (
    "licensing/evidence/translation-catalogues"
)

EVIDENCE = ROOT / (
    "licensing/evidence/translation-models/archives"
)

WORK = ROOT / ".build/translation-archive-audit"

EVIDENCE.mkdir(parents=True, exist_ok=True)
WORK.mkdir(parents=True, exist_ok=True)

CSC_IP = "86.50.254.19"

SELECTION = {}

for provider in ("translatelocally", "opus-mt", "hplt"):

    catalogue = json.loads(
        (CATALOGUES / (provider + ".json")).read_text()
    )

    SELECTION[provider] = list(dict.fromkeys(
        model["shortName"]
        for model in catalogue["models"]
    ))

HASH = re.compile(r"^[a-fA-F0-9]{64}$")

MAX_ARCHIVE = 536870912
MAX_NOTICE = 1048576
MAX_EXPANDED = 2147483648

def digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(
            f, "sha256"
        ).hexdigest()

results = []

for provider, names in SELECTION.items():

    catalogue = json.loads(
        (CATALOGUES / (provider + ".json")).read_text()
    )

    for name in names:

        print(
            "\n===", provider, name, "===",
            flush=True
        )

        record = {
            "provider": provider,
            "name": name,
            "approved": False
        }

        try:

            model = next(
                m for m in catalogue["models"]
                if m.get("shortName") == name
            )

            checksum = model.get(
                "checksum", ""
            ).lower()

            url = model["url"]

            parsed = urlsplit(url)

            assert parsed.scheme == "https"
            assert not parsed.username
            assert not parsed.password
            assert HASH.fullmatch(checksum)

            archive = WORK / (
                checksum + ".tar.gz"
            )

            if not (
                archive.is_file()
                and digest(archive) == checksum
            ):

                temporary = archive.with_suffix(".part")

                options = []

                if parsed.hostname == "object.pouta.csc.fi":
                    options = [
                        "--resolve",
                        f"object.pouta.csc.fi:443:{CSC_IP}"
                    ]

                subprocess.run([
                    "curl", "-fsSL",
                    "--retry", "3",
                    "--proto", "=https",
                    "--proto-redir", "=https",
                    "--connect-timeout", "20",
                    "--max-time", "600",
                    "--max-filesize", str(MAX_ARCHIVE),
                    *options,
                    url,
                    "-o", str(temporary)
                ], check=True)

                assert digest(temporary) == checksum

                temporary.replace(archive)

            print("PASS: Archive SHA256")

            destination = EVIDENCE / provider / name
            destination.mkdir(
                parents=True, exist_ok=True
            )

            inventory = []
            notices = []
            expanded = 0

            # Inspect the archive without extracting files.
            with tarfile.open(
                archive, mode="r|gz"
            ) as tar:

                for member in tar:

                    if len(inventory) >= 10000:
                        raise ValueError(
                            "Too many archive members"
                        )

                    expanded += member.size

                    if expanded > MAX_EXPANDED:
                        raise ValueError(
                            "Expanded size limit exceeded"
                        )

                    inventory.append({
                        "name": member.name,
                        "size": member.size,
                        "regular_file": member.isfile()
                    })

                    if not member.isfile():
                        continue

                    basename = Path(
                        member.name
                    ).name.lower()

                    interesting = (
                        any(word in basename for word in (
                            "license", "licence", "copying",
                            "copyright", "notice", "readme",
                            "model_card", "model-card",
                            "provenance", "training"
                        ))
                        or basename.endswith(
                            (".yml", ".yaml")
                        )
                    )

                    if (
                        not interesting
                        or member.size > MAX_NOTICE
                    ):
                        continue

                    file = tar.extractfile(member)

                    if file is None:
                        continue

                    raw = file.read(MAX_NOTICE + 1)

                    if len(raw) > MAX_NOTICE:
                        continue

                    filename = (
                        f"{len(notices):03d}-evidence.txt"
                    )

                    (destination / filename).write_bytes(
                        raw
                    )

                    notices.append({
                        "archive_path": member.name,
                        "evidence_file": filename,
                        "sha256": hashlib.sha256(
                            raw
                        ).hexdigest()
                    })

                    print("\n---", member.name, "---")

                    print(
                        raw.decode(
                            "utf-8", errors="replace"
                        )[:12000]
                    )

            record.update({
                "url": url,
                "archive_sha256": checksum,
                "archive_size": archive.stat().st_size,
                "archive_verified": True,
                "catalogue_metadata": model,
                "files": inventory,
                "notices": notices
            })

            (destination / "verification.json").write_text(
                json.dumps(record, indent=2) + "\n"
            )

            print("\nArchive members:", len(inventory))
            print("Evidence files:", len(notices))

            if not notices:
                print("No matching licence or documentation files")

        except Exception as exc:

            record["error"] = str(exc)

            print("ERROR:", repr(exc))

        results.append(record)

(EVIDENCE / "sample-audit.json").write_text(
    json.dumps(results, indent=2) + "\n"
)

print("\n=== FINAL SUMMARY ===")
print("Candidates:", len(results))
print("Verified archives:", sum(
    r.get("archive_verified", False)
    for r in results
))
print("Errors:", sum(
    "error" in r for r in results
))
print("Public approvals: 0")
