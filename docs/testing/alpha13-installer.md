# Across Alpha 13 — Voice installer validation

Date: 8 December 2026
Platform: Debian 13 / x86_64
Compiler: GCC 14.2.0

## Results

- Initial installer tests: 5/5 PASS
- Synthetic archive regression tests: 23/23 PASS
- Missing shared data dependency tests: 2/2 PASS

Total: 30/30 PASS.

## Compatibility

Both original Sherpa archives and new Across-format
shared-data archives installed successfully.

Existing installations are protected.
Cancelled installations are cleaned up.
Invalid manifests and unsafe archives are rejected.
Legacy voices remain usable without shared data.

## Cori High development archive

Original archive: 115574061 bytes
Across archive: 108313837 bytes
Reduction: 7260224 bytes (6.28%)

SHA256:
d456d9b1d101f9952549784294e181d6597518e50fb4a0af77657139a131e774

The original neural model and tokens remain unchanged.

## Limitations

Synthetic test fixtures do not validate neural inference.
AArch64 installation and speech testing remain outstanding.
Public redistribution approval has not been granted.
