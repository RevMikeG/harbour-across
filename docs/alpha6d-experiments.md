# Alpha6d: offline model preparation

The app and RPM remain Alpha6c. These host-only scripts are experimental.
Do not publish packs before checking the model-specific licence, attribution,
tokenizer/shortlist match and native translation quality.

## Tatoeba / Marian

References:
- https://github.com/Helsinki-NLP/Tatoeba-Challenge
- https://github.com/Helsinki-NLP/OPUS-MT-app
- https://helsinki-nlp.github.io/OpusDistillery/configs/configuration_files.html

Use a host-native marian-conv compiled from the same Marian revision as the
Sailfish engine (2781d735d4a10dca876d61be587afdab2726293c).
Do not use the ARM cross-built converter on x86. Select an existing distilled
bilingual NPZ with matching SentencePiece models and binary shortlist.
The tool does not train, generate shortlists or add calibrated alphas.
Use --alphas only for a checkpoint already containing calibration data.
Multilingual models requiring special tags are deliberately excluded.
Run:

    python3 scripts/prepare-bergamot-pack.py --help

The resulting local archive and manifest are not automatically published.
Test native CLI output against the original model on several sentences,
including punctuation, names and numbers. Record device peak RAM and latency.
A nonempty translation alone does not prove correctness.

## M2M-100 (Alpha7 preparation)

References:
- https://huggingface.co/facebook/m2m100_418M
- https://opennmt.net/CTranslate2/guides/transformers.html
- https://opennmt.net/CTranslate2/installation.html

The Python tool is host-only, requires torch, transformers, sentencepiece,
huggingface_hub and ctranslate2 in an isolated environment. Pin versions
and upstream revision before reproducible conversion. Allow several GiB
of disk and RAM; avoid running on the busy Fediverse host until measured.
Run:

    python3 scripts/prepare-m2m100.py --help

The host smoke test uses source-language token and forced target-language
prefix, with no English pivot. It records per-file hashes and model metadata.
For Alpha7, build CTranslate2 and SentencePiece as an isolated native ARM64
library using CPU/Ruy, without CUDA, MKL, or a Python runtime on the phone.
Use the existing engine isolation strategy, verify ABI and dependencies,
then compare direct German-French output on ARM64 against host results.
Do not enable universal pack download until model files, licence notice,
tokenization, memory use, and cancellation are verified.
