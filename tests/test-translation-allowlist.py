#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0

from pathlib import Path
from copy import deepcopy
import importlib.util
import unittest

ROOT = Path(__file__).resolve().parents[1]

spec = importlib.util.spec_from_file_location(
    "generator",
    ROOT / "scripts/generate-translation-allowlist.py"
)

generator = importlib.util.module_from_spec(spec)
spec.loader.exec_module(generator)


class ApprovalTests(unittest.TestCase):

    def setUp(self):

        self.model = {
            "id": "test-model",
            "approved": True,
            "identity": {
                "provider": "translatelocally",
                "name": "de-en-tiny",
                "url": "https://example.org/model.tar.gz",
                "archive_sha256": "a" * 64,
                "archive_size": 1000
            },
            "licensing": {
                "model_license": "CC-BY-SA-4.0",
                "licence_scope_reviewed": True,
                "attribution_reviewed": True,
                "distribution_method": "direct-upstream",
                "evidence": ["synthetic-test-evidence"]
            },
            "verification": {
                "archive_verified": True
            },
            "release_review": {
                "language_identity_reviewed": True,
                "compatibility_reviewed": True,
                "attribution": "Test creator",
                "licence_url":
                    "https://creativecommons.org/licenses/by-sa/4.0/",
                "directions": [
                    {"source": "de", "target": "en"}
                ]
            }
        }

    def compile(self):

        return generator.compile_model(self.model)

    def test_approved_model(self):

        result = self.compile()

        self.assertEqual(len(result), 1)
        self.assertEqual(result[0]["archive_size"], 1000)

    def test_unapproved_model(self):

        self.model["approved"] = False
        self.assertEqual(self.compile(), [])

    def test_missing_licence(self):

        self.model["licensing"]["model_license"] = None
        with self.assertRaises(ValueError):
            self.compile()

    def test_missing_attribution(self):

        self.model["release_review"]["attribution"] = ""
        with self.assertRaises(ValueError):
            self.compile()

    def test_unreviewed_scope(self):

        self.model["licensing"]["licence_scope_reviewed"] = False
        with self.assertRaises(ValueError):
            self.compile()

    def test_unreviewed_attribution(self):

        self.model["licensing"]["attribution_reviewed"] = False
        with self.assertRaises(ValueError):
            self.compile()

    def test_unverified_archive(self):

        self.model["verification"]["archive_verified"] = False
        with self.assertRaises(ValueError):
            self.compile()

    def test_invalid_checksum(self):

        self.model["identity"]["archive_sha256"] = "invalid"
        with self.assertRaises(ValueError):
            self.compile()

    def test_insecure_url(self):

        self.model["identity"]["url"] = "http://example.org/model"
        with self.assertRaises(ValueError):
            self.compile()

    def test_invalid_size(self):

        self.model["identity"]["archive_size"] = 0
        with self.assertRaises(ValueError):
            self.compile()

    def test_excessive_size(self):

        self.model["identity"]["archive_size"] = 536870913
        with self.assertRaises(ValueError):
            self.compile()

    def test_missing_directions(self):

        self.model["release_review"]["directions"] = []
        with self.assertRaises(ValueError):
            self.compile()

    def test_unreviewed_language_identity(self):

        self.model["release_review"]["language_identity_reviewed"] = False
        with self.assertRaises(ValueError):
            self.compile()

    def test_unreviewed_compatibility(self):

        self.model["release_review"]["compatibility_reviewed"] = False
        with self.assertRaises(ValueError):
            self.compile()

    def test_multilingual_archive(self):

        self.model["release_review"]["directions"].append(
            {"source": "nl", "target": "en"}
        )

        self.assertEqual(len(self.compile()), 2)

    def test_duplicate_direction(self):

        directions = self.model["release_review"]["directions"]
        directions.append(deepcopy(directions[0]))

        with self.assertRaises(ValueError):
            self.compile()

    def test_missing_evidence(self):

        self.model["licensing"]["evidence"] = []
        with self.assertRaises(ValueError):
            self.compile()

    def test_unknown_provider(self):

        self.model["identity"]["provider"] = "unknown"
        with self.assertRaises(ValueError):
            self.compile()

    def test_same_language_direction(self):

        self.model["release_review"]["directions"] = [
            {"source": "en", "target": "en"}
        ]

        with self.assertRaises(ValueError):
            self.compile()


class MozillaApprovalTests(unittest.TestCase):

    def setUp(self):

        self.model = {
            "id": "mozilla-en-sv-test",
            "approved": True,
            "identity": {
                "provider": "Mozilla",
                "source": "en",
                "target": "sv",
                "version": "3.0",
                "architecture": "tiny",
                "files": [
                    {
                        "role": role,
                        "url": (
                            "https://firefox-settings-attachments.cdn.mozilla.net/"
                            + role + ".zst"
                        ),
                        "hash": "a" * 64,
                        "rawHash": "b" * 64,
                        "size": 1000,
                        "rawSize": 2000
                    }
                    for role in ("lex", "model", "vocab")
                ]
            },
            "licensing": {
                "model_license": "MPL-2.0",
                "licence_scope_reviewed": True,
                "attribution_reviewed": True,
                "distribution_method": "direct-upstream",
                "evidence": ["synthetic-test-evidence"]
            },
            "verification": {
                "model_bytes_verified": True
            },
            "release_review": {
                "language_identity_reviewed": True,
                "compatibility_reviewed": True,
                "attribution": "Mozilla test attribution",
                "licence_url":
                    "https://mozilla.org/MPL/2.0/"
            }
        }

    def compile(self):
        return generator.compile_model(self.model)

    def test_valid_mozilla_model(self):
        result = self.compile()
        self.assertEqual(len(result), 1)
        self.assertEqual(
            result[0]["identity"]["provider"],
            "mozilla"
        )

    def test_unapproved_model(self):
        self.model["approved"] = False
        self.assertEqual(self.compile(), [])

    def test_unverified_model(self):
        self.model["verification"]["model_bytes_verified"] = False
        with self.assertRaises(ValueError):
            self.compile()

    def test_wrong_version(self):
        self.model["identity"]["version"] = "4.0"
        with self.assertRaises(ValueError):
            self.compile()

    def test_wrong_architecture(self):
        self.model["identity"]["architecture"] = "base"
        with self.assertRaises(ValueError):
            self.compile()

    def test_missing_component(self):
        self.model["identity"]["files"].pop()
        with self.assertRaises(ValueError):
            self.compile()

    def test_duplicate_component(self):
        files = self.model["identity"]["files"]
        files.append(deepcopy(files[0]))
        with self.assertRaises(ValueError):
            self.compile()

    def test_invalid_compressed_hash(self):
        self.model["identity"]["files"][0]["hash"] = "invalid"
        with self.assertRaises(ValueError):
            self.compile()

    def test_invalid_decompressed_hash(self):
        self.model["identity"]["files"][0]["rawHash"] = "invalid"
        with self.assertRaises(ValueError):
            self.compile()

    def test_wrong_attachment_host(self):
        self.model["identity"]["files"][0]["url"] = (
            "https://example.org/model.zst"
        )
        with self.assertRaises(ValueError):
            self.compile()

    def test_insecure_attachment(self):
        f = self.model["identity"]["files"][0]
        f["url"] = f["url"].replace("https:", "http:")
        with self.assertRaises(ValueError):
            self.compile()

    def test_zero_compressed_size(self):
        self.model["identity"]["files"][0]["size"] = 0
        with self.assertRaises(ValueError):
            self.compile()

    def test_excessive_raw_size(self):
        self.model["identity"]["files"][0]["rawSize"] = 536870913
        with self.assertRaises(ValueError):
            self.compile()

    def test_excessive_total_size(self):
        for f in self.model["identity"]["files"]:
            f["rawSize"] = 536870912
        with self.assertRaises(ValueError):
            self.compile()

    def test_same_language(self):
        self.model["identity"]["target"] = "en"
        with self.assertRaises(ValueError):
            self.compile()

    def test_canonical_file_order(self):
        self.model["identity"]["files"].reverse()
        result = self.compile()
        self.assertEqual(
            [f["role"] for f in result[0]["identity"]["files"]],
            ["lex", "model", "vocab"]
        )

    def test_split_vocabulary(self):
        files = self.model["identity"]["files"]
        vocab = files.pop()
        for role in ("srcvocab", "trgvocab"):
            f = deepcopy(vocab)
            f["role"] = role
            files.append(f)

        self.assertEqual(len(self.compile()), 1)

    def test_missing_attribution(self):
        self.model["release_review"]["attribution"] = ""
        with self.assertRaises(ValueError):
            self.compile()

    def test_unreviewed_licence_scope(self):
        self.model["licensing"]["licence_scope_reviewed"] = False
        with self.assertRaises(ValueError):
            self.compile()

    def test_unreviewed_compatibility(self):
        self.model["release_review"]["compatibility_reviewed"] = False
        with self.assertRaises(ValueError):
            self.compile()


if __name__ == "__main__":
    unittest.main(verbosity=2)
