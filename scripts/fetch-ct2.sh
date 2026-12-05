#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .build
fetch() {
  local url="$1" tag="$2" dest="$3"
  if [[ ! -d "$dest/.git" ]]; then
    git clone --branch "$tag" --depth 1 --recurse-submodules "$url" "$dest"
  fi
  test "$(git -C "$dest" rev-parse HEAD)" = "$(git -C "$dest" rev-parse "$tag^{commit}")"
  git -C "$dest" submodule update --init --recursive
  git -C "$dest" rev-parse HEAD
}
fetch https://github.com/OpenNMT/CTranslate2.git v4.6.0 .build/ctranslate2
fetch https://github.com/google/sentencepiece.git v0.2.0 .build/ct2-sentencepiece
