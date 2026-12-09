# Across 0.3.0 Alpha 15d1

Date: 2026-12-09
RPM release: 15.4
Architecture: aarch64

## Validation

| Suite | Passed | Failed |
|---|---:|---:|
| Development installer | 30 | 0 |
| Production installer | 30 | 0 |
| Attribution recovery | 24 | 0 |
| Catalogue regression | 501 | 0 |
| Native upgrade regression | 41 | 0 |
| Native v2 installation | 17 | 0 |
| Total | 643 | 0 |

Skipped: 0

## M2M-100 v2

- Provider: Facebook AI / Meta AI
- Model licence: MIT
- Engine: CTranslate2 4.6.0
- Quantisation: INT8
- Languages: 100
- Runtime files verified: 8/8
- Archive entries verified: 13/13
- Archive bytes: 461593146
- SHA256: fae2e411299284f4eccfa30f81b476cebd26672adad754b9e6c7019ba6664206

## Conclusions

Existing v1 installations remain functional.
Existing model attribution recovered through file verification.
V2 installation and offline translation validated natively.
Licence and attribution persist after restarting Across.
All other engines remain operational.
No crashes or freezes reported.

## Limitations

Translation quality varies by language.
Original conversion environment reproducibility is not established.
Public application distribution remains blocked.
