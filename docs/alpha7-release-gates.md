# 0.3.0 release gates

Internal Alpha 7 only; do not publish a binary release until all gates pass.

- [ ] Audit actual language codes from all four live translation catalogues, the universal manifest, OCR, Whisper and the voice catalogue; resolve any unrecognised labels, including regional variants.
- [ ] Test native UI and language sorting on the Jolla; verify history and cached catalogues use the registry.
- [ ] Review exact licences and notices for Sherpa-ONNX v1.13.8, eSpeak NG, ONNX Runtime, Piper phonemisation and every statically linked dependency. Review MPL-2.0 secondary-licence provisions and GPL combined-work obligations before choosing release terms; do not assume a private shared library avoids them.
- [ ] Audit individual voice model cards, attribution and usage terms; exclude incompatible or unclear entries from the public catalogue.
- [ ] Pin upstream source revisions and checksums, capture all local patches, add reproducible SDK build scripts including Bzip2, Whisper and Sherpa, and provide corresponding source and required build/install instructions.
- [ ] Update RPM licence metadata and packaged notices following the audit.
- [ ] Final offline regression tests and Harbour validation; update public release documentation only after clearance.
