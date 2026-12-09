#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
build="$root/.build/piper-aarch64-local"
prefix="$build/espeak_ng-install"
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu
test -f "$prefix/include/espeak-ng/speak_lib.h"
mapfile -t mainlibs < <(find "$prefix" -type f -name libespeak-ng.a | sort)
if [[ "${#mainlibs[@]}" != 1 ]]; then
    echo "Expected one static eSpeak library under $prefix" >&2
    find "$build" -name 'libespeak*' -print >&2
    exit 1
fi
libs=("${mainlibs[0]}")
# Some pinned builds install these separately; only link available static
# dependencies from the same eSpeak/Piper build tree, never host libraries.
for name in libucd.a libucd-tools.a libsonic.a libpcaudio.a libpcaudiolib.a; do
    candidate="$(find "$prefix" "$build" -type f -name "$name" -print -quit)"
    if [[ -n "$candidate" ]]; then libs+=("$candidate"); fi
done
dest="$build/libacross-espeak.so"
tmp="$dest.tmp"
g++ -std=c++17 -O2 -fPIC -fvisibility=hidden -shared \
    -I"$prefix/include" \
    experiments/espeak-fallback/engine.cpp \
    -Wl,--exclude-libs,ALL -Wl,-z,defs \
    -Wl,--start-group "${libs[@]}" -Wl,--end-group \
    -pthread -lm -ldl -o "$tmp"
for symbol in across_espeak_languages across_espeak_shutdown lingua_tts_prepare lingua_tts_cancel lingua_tts_free lingua_tts_generate; do
    nm -D --defined-only "$tmp" | awk '{print $3}' | grep -Fx "$symbol" >/dev/null
done
mv "$tmp" "$dest"
echo "PASS: Private eSpeak fallback adapter built"
readelf -d "$dest" | grep NEEDED
sha256sum "$dest"
