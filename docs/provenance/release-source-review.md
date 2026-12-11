# Across 0.3.0 — Source review

Reviewed: 11 December 2026
Architecture: AArch64

## ONNX Runtime

Version: 1.28.2
Source revision:
33ca9628233dc8f002435e868d4c2e9f82766ca1

Distributor build recipe:
6314c7b252578dc0b8ddd3919b593c4359812818

GitHub Actions run: 33741118071

The archived aarch64-217 workflow defaults to version
1.28.2 and writes the selected version to
ONNXRUNTIME_VERSION before compilation.

The older 1.27.1 value in the checked-in version file
is therefore not a contradiction.

The three upstream submodules and 23 selected dependency
source archives have been collected.

## Speech dependencies

Shared eSpeak NG source:
ed530aa113046142eb5115cf2fc9157854d0ffe1

Piper intended upstream source revisions:

eSpeak NG:
212928b394a96e8fd2096616bfd54e17845c48f6

OpenJTalk:
4a1ef70897689d2ee6b8f9be35454a3a4b15b289

Sonic:
fbf75c3d6d846bad3bb3d456cbc5d07d9fd8c104

The actual local source trees used for compilation are
included in the source archive, including local changes.

The shared eSpeak data source and Piper fetched
dependencies are now explicitly included.

## Verification

Build 20 source archive checksum: PASS
Build 20 RPM identity: previously matched
Release voice catalogue: PASS
Launcher icon attribution in RPM: PASS

## Piper reconstruction results — 11 December 2026

The maintainer reports successful separate AArch64 builds of the Piper adapter and native Piper 1.9.0 with eSpeak NG and OpenJTalk. The adapter and native library respectively match the original exported symbols and dynamic dependencies. Native Piper exports exactly seven functions; both native libraries are approximately 30 MB. SHA-256 values differ; byte-identical reproducibility is not established. The reconstruction reuses the existing ONNX Runtime static archive and does not establish independent ONNX reconstruction or runtime equivalence. The original working libraries remain untouched.

The translation approval generator reports 105 compiled entries and 11 exact-identity language mappings; the release voice validator reports one approved voice. These checks verify registry policy and do not establish licence compliance of every dependency.

## Remaining review

Confirm dependency source identity and licence coverage.
Complete portable build and reconstruction instructions.
Validate the final production RPM and matching source archive.

This record is not yet final distribution clearance.
