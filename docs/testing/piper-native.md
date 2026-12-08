# Across — Native Piper feasibility tests

Date: 8 December 2026
Platform: Debian 13 x86_64
Compiler: GCC 14.2.0
Piper: 1.9.0
ONNX Runtime: 1.22.0

## Source revisions

Piper:
71d01e8d40ca78e66723047d4464b445fa47e1ff

eSpeak NG:
212928b394a96e8fd2096616bfd54e17845c48f6

OpenJTalk:
4a1ef70897689d2ee6b8f9be35454a3a4b15b289

## Native synthesis

PASS: Cori High (legacy Piper)
PASS: Cori Medium (modern Piper)
PASS: Thorsten Medium (modern Piper)
PASS: SIWIS Medium (modern Piper)

All four voices successfully generated audio,
as confirmed by the developer.

## Limitations

Full reference phoneme sequence equivalence,
AArch64 performance, cancellation, memory usage
and Sailfish integration remain unverified.

No public distribution approval is implied.
