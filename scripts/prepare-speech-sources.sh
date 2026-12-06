#!/usr/bin/env bash
# Host-side preparation. Refuse to alter existing source trees.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .build
for dep in whisper.cpp sherpa-onnx; do
  if [[ -e ".build/$dep" ]]; then echo "Existing .build/$dep; use a fresh checkout" >&2; exit 1; fi
done
git clone https://github.com/ggml-org/whisper.cpp.git .build/whisper.cpp
git -C .build/whisper.cpp checkout --detach 4979e04f5dcaccb36057e059bbaed8a2f5288315
git clone https://github.com/k2-fsa/sherpa-onnx.git .build/sherpa-onnx
git -C .build/sherpa-onnx checkout --detach 11afbd009a7f8c08f4bcf2fc1b265d0df4670fbf
patch -d .build/whisper.cpp -p1 < patches/speech/whisper.patch
patch -d .build/sherpa-onnx -p1 < patches/speech/sherpa.patch
