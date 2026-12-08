# Alpha 15 voice packaging validation

Date: 8 December 2026

## Host synthesis

- Original creator voices: 8/8 PASS
- Legacy Piper configurations: 11/11 PASS

## Installer regression

- Sherpa installer: 23/23 PASS
- Native Piper installer: 24/24 PASS
- Total automated installer tests: 47/47 PASS

## Real voice archives

- Cori High: PASS
- Original Cori Medium: PASS
- Kristin Medium: PASS
- Norman Medium: PASS
- LJSpeech Medium: PASS
- LJSpeech High: PASS
- Bryce Medium: PASS
- John Medium: PASS

All eight development archives passed the production
voice archive extractor on the Linux development host.

## Conclusion

Total recorded test passes: 74/74.

Legacy Piper configurations without an explicit
phoneme_type are now supported.

Model binaries and original configurations are
verified against recorded SHA256 checksums.

Public distribution remains blocked.

Individual target-device synthesis validation
and final licensing reviews remain outstanding.
