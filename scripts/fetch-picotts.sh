#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
commit=848b3f2a1809a27fd190e0795a8fd48e038db81d
repo="$root/.build/pico-ahead-source"
mkdir -p "$root/.build"
if [[ ! -d "$repo/.git" ]]; then
  git init "$repo"
  git -C "$repo" remote add origin https://github.com/RevMikeG/harbour-ahead.git
fi
if ! git -C "$repo" cat-file -e "$commit^{commit}" 2>/dev/null; then
  git -C "$repo" fetch --depth 1 origin "$commit"
fi
mkdir -p "$root/.build/picotts-import"
git -C "$repo" archive "$commit" third_party/picotts assets/picotts/voices | tar -xf - -C "$root/.build/picotts-import"
test -s "$root/.build/picotts-import/third_party/picotts/lib/picoapi.c"
test -s "$root/.build/picotts-import/assets/picotts/voices/en-GB_ta.bin"
echo "Imported pinned PicoTTS sources, licences and voices from Ahead"
