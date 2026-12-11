#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

root="$PWD"

test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu

sherpa="${ACROSS_SHERPA_ROOT:-$root/../harbour-lingua-repro}"

ort="${ACROSS_ONNXRUNTIME_ROOT:-$sherpa/.build/sherpa-aarch64/_deps/onnxruntime-src}"

ort="$(realpath "$ort")"

work="$root/.build/piper-reconstruction"

test -s "$ort/lib/libonnxruntime.a"

test -d "$ort/include"

if [[ -e "$work" ]]; then
    echo "Reconstruction directory already exists: $work"
    exit 1
fi

mkdir -p "$work"

cp -a "$root/.build/piper-aarch64-source" "$work/source"

cp -a "$root/.build/piper-aarch64-deps" "$work/deps"

python3 - "$root" "$work" <<'PY'
from pathlib import Path
import sys

root = Path(sys.argv[1])
work = Path(sys.argv[2])

p = work / "source/libpiper/CMakeLists.txt"
s = p.read_text()

old = "/home/mike/sailfish-dev/harbour-across"

replacements = {
    old + "/.build/piper-aarch64-deps":
        str(work / "deps"),
    old + "/experiments/piper/exports.map":
        str(root / "experiments/piper/exports.map"),
}

for before, after in replacements.items():
    s = s.replace(before, after)

p.write_text(s)

print("PASS: Local Piper paths relocated")
PY

cmake \
    -S "$work/source/libpiper" \
    -B "$work/build" \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
    -DONNXRUNTIME_DIR="$ort" \
    -DCMAKE_SHARED_LINKER_FLAGS="-Wl,--version-script=$root/experiments/piper/exports.map -Wl,-z,defs" \
    -DPIPER_BUILD_TESTS=OFF

cmake --build "$work/build" \
    --target piper \
    --parallel 2

test -s "$work/build/libpiper.so"

readelf -h "$work/build/libpiper.so"

readelf -d "$work/build/libpiper.so"

nm -D --defined-only "$work/build/libpiper.so"

sha256sum "$work/build/libpiper.so"

echo "PASS: Native Piper reconstruction compiled"
