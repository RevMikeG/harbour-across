# Across 0.3.0 Alpha 12

Test date: 8 December 2026
Tester: Mike Green
Platform: Jolla / Sailfish OS / AArch64

## Package

RPM: harbour-across-0.3.0-12.aarch64.rpm

SHA256:
43b2338a4fb29dc9e14fb1a6bf7d98c561fc041cfc4afc8661310a54aceadc46

## Regression tests

- PASS: Upgrade from Alpha 11 succeeds
- PASS: About page displays Alpha 12
- PASS: Existing settings and history retained
- PASS: Existing models and voices retained
- PASS: All 355 installed shared data checksums pass
- PASS: Cori High works with original data
- PASS: Cori High works with shared data
- PASS: Terminal confirms shared data directory
- PASS: Pronunciation sounds correct
- PASS: Speech speed adjustment works
- PASS: Stop playback works
- PASS: Repeated speech generation works
- PASS: Switching to another voice works
- PASS: Shared-data speech works in flight mode
- PASS: Bergamot translation works
- PASS: M2M-100 translation works
- PASS: Camera OCR works
- PASS: Whisper speech recognition works
- PASS: No crashes or freezes

Result: 19/19 PASS.

## Shared eSpeak NG data

Source revision:
ed530aa113046142eb5115cf2fc9157854d0ffe1

- 355 verified data files.
- 343 files identical to Sherpa's bundled data.
- All core phoneme tables identical.
- 13/13 host phonemization comparisons identical.
- Successful native AArch64 runtime testing with Cori High.
- Existing per-voice data retained.

## Distribution status

Internal development build only.

Shared data remains experimental and restricted to Cori High
through ACROSS_TEST_SHARED_ESPEAK.

Model licensing approvals, complete corresponding source
provision and public distribution clearance remain outstanding.
