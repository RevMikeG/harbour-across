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

## Jolla performance benchmarks

All four voices generated valid 22050 Hz audio.

| Voice | Load (s) | Synthesis (s) | Audio (s) | RTF |
|---|---:|---:|---:|---:|
| Thorsten Medium | 1.04861 | 0.471461 | 4.72526 | 0.0997745 |
| Cori High | 2.17669 | 2.82069 | 5.01551 | 0.562393 |
| Cori Medium | 1.04105 | 0.327904 | 3.2624 | 0.10051 |
| SIWIS Medium | 1.05876 | 0.526656 | 5.43347 | 0.096928 |

Medium-quality models achieve approximately
10 times real-time synthesis speed.

High-quality Cori achieves approximately
1.78 times real-time synthesis speed.

These are standalone cold-start measurements.
Warm-cache performance, peak memory usage,
battery consumption and sustained performance
remain to be measured.

A controlled comparison with Sherpa has not
yet been conducted.
