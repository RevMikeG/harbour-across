# Beta licensing review

Status: preliminary component-level review; not a completed redistribution clearance.

The repository currently has no application-level LICENSE. MPL-2.0 is proposed for the original Lingua code, subject to the copyright holder's approval. Existing third-party licences and notices must remain intact.

| Component | Upstream licence (primary) | Source |
| --- | --- | --- |
| Bergamot | MPL-2.0 | https://github.com/browsermt/bergamot-translator |
| Marian | MIT | https://github.com/browsermt/marian-dev |
| CTranslate2 | MIT | https://github.com/OpenNMT/CTranslate2 |
| SentencePiece | Apache-2.0 | https://github.com/google/sentencepiece |
| Tesseract | Apache-2.0 | https://github.com/tesseract-ocr/tesseract |
| Leptonica | BSD-style | https://github.com/DanBloomberg/leptonica |
| libarchive | BSD-style, see component notices | https://github.com/libarchive/libarchive |
| zstd | BSD-3-Clause option | https://github.com/facebook/zstd |
| zlib | Zlib | https://github.com/madler/zlib |
| PCRE2 | BSD-3-Clause with PCRE2 exception | https://github.com/PCRE2Project/pcre2 |

This table does not exhaust transitive dependencies (including Marian and CTranslate2 CPU kernels, tokenisation libraries, and submodules). Verify exact checked-out revisions, copyright notices and linked components against the actual SDK build. Do not treat this table as a substitute for the licence texts.

## Release gates

- Obtain the copyright holder's approval for the application licence and review any incorporated application code or assets for provenance.
- Inspect all linked dependency licences, including nested submodules, and update the RPM License field accordingly.
- Ensure required notices are shipped. The current notice collector does not match British-spelled LICENCE files or names such as COPYRIGHT; zlib also carries licensing in its source headers. Explicitly inspect these.
- Provide corresponding source for MPL-covered files including build-time modifications, and retain applicable source notices. Record the exact revisions and build patches for reproducibility. A public upstream link alone does not cover locally modified files.
- Review the separate model repository and model-specific terms. The application RPM does not bundle translation or OCR weights.
- Rebuild after metadata or notice changes, rerun Harbour validation and verify installation before publishing.
