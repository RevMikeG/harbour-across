# Alpha6 model source audit

TranslateLocally and OPUS-MT use checksum-bearing archive catalogues. Mozilla's
official registry is a separate format:
https://storage.googleapis.com/moz-fx-translations-data--303e-prod-translations-data/db/models.json

Mozilla publishes separate compressed model, shortlist and vocabulary files.
Registry examples have a SHA-256 for the uncompressed weights but no hash for
the vocabulary or shortlist. Do not advertise those as fully verified downloads.
Investigate Firefox Remote Settings attachment metadata for complete hashes,
matching model versions and supported compression. Restrict initial support to
compatible release models; test native ARM inference before enabling.
The older Mozilla evaluation script documents shared/split vocabularies and
intgemm precision:
https://github.com/mozilla/firefox-translations-models/blob/main/evals/translators/bergamot.sh

Alpha6b extends archive installation for split vocabularies and distinguishes
intgemm8 from intgemm alpha precision. No Mozilla download provider is enabled.
Model-specific licence review is still required. No pivot translation.

Run the read-only audit on the development host:
`python3 scripts/audit-model-repositories.py --pairs`.
Counts use raw language codes and do not establish native engine compatibility.

## Alpha6c

HPLT's official TranslateLocally-compatible archive catalogue is now enabled:
https://raw.githubusercontent.com/hplt-project/bitextor-mt-models/refs/heads/main/models.json

The catalogue provides SHA-256 checksums and source tags. The Galician label
is corrected locally because the upstream gl tag is incorrectly labelled Arabic.
Existing TranslateLocally and OPUS-MT models retain priority at equal model type.
Full OPUS-MT and Tatoeba training checkpoints still require conversion and
native compatibility validation, not merely another catalogue URL. Mozilla
Remote Settings v2 has attachment and decompressed hashes but uses zstd and
newer model versions; a compatible native loader must be validated before enabling.
