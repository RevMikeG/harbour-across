# Across — Native Piper AArch64 validation

Date: 8 December 2026

## Build environment

Target: SailfishOS-5.1.0.11-aarch64
Compiler: GCC 13.4.0
Piper: 1.9.0
ONNX Runtime: 1.28.2 (static)
Native library: approximately 34 MiB
Phonemization data: 365 files, approximately 19 MiB

## Device regression tests

PASS: All package checksums pass
PASS: Native Piper library loads
PASS: Cori High generates speech
PASS: Modern Cori Medium generates speech
PASS: Modern Thorsten generates speech
PASS: Modern SIWIS generates speech
PASS: British English pronunciation sounds correct
PASS: German pronunciation sounds correct
PASS: French pronunciation sounds correct
PASS: Repeat all four tests in flight mode
PASS: Existing Across application still works

Passed: 11/11

## Conclusion

Native Piper is technically viable on Sailfish OS
AArch64 with the existing ONNX Runtime 1.28.2
static library.

Both legacy and modern voice models successfully
generate speech without network connectivity.

## Outstanding work

- Performance and memory benchmarking
- Wider legacy voice compatibility testing
- Reference phoneme sequence comparisons
- Cancellation and repeated synthesis testing
- Across application integration
- Portable and reproducible build scripts
- Dependency licensing and corresponding source
- Individual voice distribution approval
