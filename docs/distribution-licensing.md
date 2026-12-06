# Across – Distribution licensing

## Application source

Original Across application source is licensed under MPL-2.0.

## Combined distribution

Across incorporates third-party software under several
open-source licences.

The neural speech synthesis engine incorporates eSpeak NG
through static linking with Sherpa-ONNX.

The proposed distribution approach is compliance with GPLv3
combined-work obligations, subject to final compatibility review.

Original upstream copyright and licence notices must be retained.

## Corresponding source

Every public binary release must be accompanied by complete
corresponding source, including:

- Across application source.
- Required third-party source trees.
- Local modifications and patches.
- Build and installation scripts.
- Dependency revisions and checksums.
- SDK and toolchain requirements.

## Downloadable models

Translation, speech recognition, OCR and speech synthesis
models are separately licensed assets.

The public voice catalogue must use an explicitly reviewed
allowlist with documented licensing and attribution.

Current voice audit:

- 173 inventoried voice archives.
- 138 verified upstream model cards.
- 59 priority candidates.
- 24 candidate languages.
- 27 candidate regional locales.

Candidate status does not constitute release approval.

## Outstanding release blockers

- ONNX Runtime 1.28.2 corresponding source.
- Complete third-party licence compatibility review.
- Verification of individual model weight licences.
- Verification of downloadable voice archive identities.
- Model attribution requirements.
- Complete corresponding source archive.
- Final Harbour validation and device regression testing.

## Release policy

Internal development builds may continue.

Public binary distribution must not proceed until all
applicable licensing and corresponding source obligations
have been satisfied.
