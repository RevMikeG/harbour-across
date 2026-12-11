#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

root="$PWD"

test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu

piper="$root/.build/piper-aarch64-local"
source="$root/.build/piper-aarch64-source"

output="${ACROSS_PIPER_ADAPTER_OUTPUT:-$root/.build/piper-adapter-verification}"

test -s "$piper/libpiper.so"

header="$(find "$source/libpiper" \
    -type f -name piper.h -print -quit)"

test -n "$header"
test -f "$header"

mkdir -p "$output"

g++ \
    -std=c++17 \
    -O2 \
    -fPIC \
    -fvisibility=hidden \
    -fvisibility-inlines-hidden \
    -shared \
    -I"$(dirname "$header")" \
    "$root/experiments/piper/engine.cpp" \
    -L"$piper" \
    -lpiper \
    -pthread \
    -Wl,-z,defs \
    -Wl,-rpath,'$ORIGIN' \
    -o "$output/libacross-piper.so"

for symbol in \
    lingua_tts_prepare \
    lingua_tts_cancel \
    lingua_tts_free \
    lingua_tts_generate \
    across_piper_clear_cache
do
    nm -D --defined-only "$output/libacross-piper.so" |
        awk '{print $3}' |
        grep -Fx "$symbol" >/dev/null
done

echo "=== ELF HEADER ==="
readelf -h "$output/libacross-piper.so"

echo "=== DYNAMIC DEPENDENCIES ==="
readelf -d "$output/libacross-piper.so"

echo "=== CHECKSUM ==="
sha256sum "$output/libacross-piper.so"

echo "PASS: Piper adapter compiled and required exports verified"
