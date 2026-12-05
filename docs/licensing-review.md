# Beta licensing review

Status: preliminary component-level review; not a completed redistribution clearance.

The maintainer approved MPL-2.0 for original Lingua code. LICENSE and COPYRIGHT are now included. Existing third-party licences and notices must remain intact.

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

- Application licence approved; review incorporated application code and assets for provenance.
- Inspect all linked dependency licences, including nested submodules, and verify the RPM License field, which now includes BSD-3-Clause and Zlib, against the actual linked components.
- Ensure required notices are shipped. The notice collector now includes LICENCE, COPYRIGHT, AUTHORS, PATENTS and LEGAL filenames, and the zlib public header. Inspect the actual packaged notices for completeness.
- Provide corresponding source for MPL-covered files including build-time modifications, and retain applicable source notices. Record the exact revisions and build patches for reproducibility. A public upstream link alone does not cover locally modified files.
- Review the separate model repository and model-specific terms. The application RPM does not bundle translation or OCR weights.
- Rebuild after metadata or notice changes, rerun Harbour validation and verify installation before publishing.
