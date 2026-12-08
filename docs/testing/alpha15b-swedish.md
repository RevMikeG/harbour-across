# Alpha 15b — Swedish NST validation

Date: 8 December 2026
Platform: Sailfish OS AArch64
Application: Across 0.3.0 Alpha 15a
Voice: piper-sv_SE-nst-medium

## Device regression

PASS: Swedish NST appears in voice settings
PASS: Swedish NST can be selected
PASS: Swedish speech generates successfully
PASS: Swedish pronunciation sounds natural
PASS: Repeated speech generation works
PASS: Speech speed adjustment works
PASS: Stop playback works
PASS: Switching from Swedish to English works
PASS: Switching back to Swedish works
PASS: Swedish speech works in flight mode
PASS: Selected Swedish voice retained after restart
PASS: No crashes or freezes

Result: 12/12 PASS

## Model provenance

Creator: KBLab, National Library of Sweden

Original ONNX revision:
2f8dbe0bb0dde986411632bf014a13cdbe6596e7

Model SHA256:
df011f56825a59dd1efc080c38a65a1ef70407e60f63050e9246f43a3d7e471e

Original creator checkpoint licence: CC0-1.0

## Limitations

The original and current ONNX LFS pointers are identical.
The original checkpoint export has not been reproduced.

The voice was manually installed for private device testing.

Final distribution licensing and archive approval remain
separate from technical validation.
