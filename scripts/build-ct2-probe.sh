#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu
root="$PWD"
test -f .build/ctranslate2/CMakeLists.txt
test -f .build/ct2-sentencepiece/CMakeLists.txt
# Independent test build. No change to Bergamot or GUI.
cmake -S "$root/experiments/ct2" -B "$root/.build/ct2-aarch64" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCT2_SOURCE="$root/.build/ctranslate2" \
  -DSPM_SOURCE="$root/.build/ct2-sentencepiece" \
  -DCMAKE_POSITION_INDEPENDENT_CODE=ON
cmake --build "$root/.build/ct2-aarch64" --target lingua-ct2-probe --parallel 2
out="$root/.build/ct2-aarch64"
test -s "$out/lingua-ct2-probe"
test -s "$out/liblingua-ct2.so"
readelf -h "$out/liblingua-ct2.so" | grep Machine
readelf -d "$out/liblingua-ct2.so" | grep NEEDED
nm -D --defined-only "$out/liblingua-ct2.so"
echo "Experimental binaries: $out/lingua-ct2-probe $out/liblingua-ct2.so"
