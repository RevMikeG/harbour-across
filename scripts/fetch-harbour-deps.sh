#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .build/harbour-src
fetch() {
  local url="$1" tag="$2" name="$3"
  local dest=".build/harbour-src/$name"
  if [[ ! -d "$dest/.git" ]]; then git clone --depth 1 --branch "$tag" "$url" "$dest"; fi
  test "$(git -C "$dest" rev-parse HEAD)" = "$(git -C "$dest" rev-parse "$tag^{commit}")"
}
fetch https://github.com/libarchive/libarchive.git v3.8.6 libarchive
fetch https://github.com/facebook/zstd.git v1.5.7 zstd
fetch https://github.com/madler/zlib.git v1.3.1 zlib
fetch https://github.com/PCRE2Project/pcre2.git pcre2-10.46 pcre2
