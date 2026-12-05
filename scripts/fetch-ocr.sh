#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .build
fetch() {
  local repo="$1" tag="$2" dest="$3"
  if [[ ! -d "$dest/.git" ]]; then
    git clone --depth 1 --branch "$tag" "$repo" "$dest"
  fi
  git -C "$dest" rev-parse HEAD
  test "$(git -C "$dest" rev-parse HEAD)" = "$(git -C "$dest" rev-parse "$tag^{commit}")"
}
fetch https://github.com/DanBloomberg/leptonica.git 1.85.0 .build/ocr-leptonica
fetch https://github.com/tesseract-ocr/tesseract.git 5.5.0 .build/ocr-tesseract
