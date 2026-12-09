# Across 0.3.0 Alpha 15c2

Date: 2026-12-09
RPM release: 15.3
Architecture: aarch64
Status: Internal development checkpoint

## Automated validation

| Suite | Passed | Failed |
|---|---:|---:|
| C++ translation approval | 433 | 0 |
| Python allowlist | 39 | 0 |
| Persistent attribution | 739 | 0 |
| Model paths | 11 | 0 |
| Production catalogue | 501 | 0 |
| Mozilla attribution recovery | 431 | 0 |
| Total | 2154 | 0 |

## Native Jolla regression

| Category | Passed |
|---|---:|
| Installation and upgrade | 7/7 |
| Translation catalogue | 10/10 |
| Installed-model attribution | 8/8 |
| New model installations | 10/10 |
| Offline operation | 6/6 |
| Existing engine regression | 9/9 |
| Total | 50/50 |

Failed: 0
Skipped: 0

Combined validation: 2204/2204.

## Translation model approvals

- Mozilla: 43
- TranslateLocally: 31
- OPUS-MT: 28
- Total approved models: 102
- Approved directional identities: 105
- HPLT models on licensing hold: 20

## Native validation conclusions

All three providers support native offline translation.
Persistent attribution works for new installations.
Existing Swedish Mozilla attribution recovered successfully.
Existing models, voices, history and settings preserved.
All existing translation, OCR and speech engines operational.
No crashes or freezes reported.

## Outstanding limitations

Translation quality has not been comprehensively evaluated.
Public approval applies to exact direct-upstream identities.
Native regression used an internal development RPM.
Application-wide public distribution remains blocked.

## RPM SHA256

0959ceddb897d710cfed42dbc72740f456aa1c6eca2d685a43ff23a411691be9  .build/rpmbuild-ui/RPMS/aarch64/harbour-across-0.3.0-15.3.aarch64.rpm
