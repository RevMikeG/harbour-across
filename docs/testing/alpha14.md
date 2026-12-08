# Across 0.3.0 Alpha 14

Date: 8 December 2026
Platform: Sailfish OS AArch64
Release: Internal development build

## Installation and migration

PASS: Upgrade from Alpha 12 succeeds
PASS: About page displays Alpha 14
PASS: Existing settings retained
PASS: History and favourites retained
PASS: Existing translation models retained
PASS: Existing neural voices retained

## Native Piper

PASS: Native Cori appears in settings
PASS: Native Cori can be selected
PASS: Speech generation works
PASS: Pronunciation sounds correct
PASS: Repeated speech generation works
PASS: Cached synthesis is faster
PASS: Speech speed adjustment works
PASS: Stop playback works
PASS: Cancellation during generation works

## Dual-engine operation

PASS: Existing Sherpa voice works
PASS: Switch from Sherpa to Piper
PASS: Switch from Piper to Sherpa
PASS: Repeated engine switching works
PASS: Selected voice retained after restart

## General regression

PASS: Bergamot translation works
PASS: M2M-100 translation works
PASS: Camera OCR works
PASS: Whisper speech recognition works
PASS: Native Piper works in flight mode
PASS: Sherpa works in flight mode
PASS: No crashes or freezes

Passed: 27/27

## Supporting validation

Standalone Piper device tests: 11/11
Original Piper adapter tests: 13/13
Restricted Piper adapter tests: 13/13

Piper exported symbols reduced from 26986 to 7.
Cached synthesis measured at 0.330598 seconds.
Cold/warm performance ratio: 4.48425.

## Conclusion

Native Piper is successfully integrated into Across.
Automatic engine selection and backward compatibility
with installed Sherpa voices have been validated.

## Outstanding work

- Voice model redistribution approval.
- Broader native Piper language validation.
- Long-running memory and resource testing.
- Translation model licensing.
- Complete corresponding source and build provenance.
- Harbour compliance.
- Public distribution remains blocked.
