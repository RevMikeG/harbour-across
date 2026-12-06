#!/usr/bin/env bash
# Capture evidence from the successful SDK build without modifying it.
set -euo pipefail
cd "$(dirname "$0")/.."
out=.build/release/speech-build-inventory
mkdir -p "$out"
for dep in whisper.cpp sherpa-onnx; do
  git -C ".build/$dep" rev-parse HEAD > "$out/$dep.revision"
  git -C ".build/$dep" diff HEAD --binary > "$out/$dep.patch"
done
for dep in eigen kissfft; do
  src=".build/sherpa-aarch64/_deps/$dep-src"
  test -d "$src"
  while IFS= read -r -d '' backup; do
    original="${backup%.original}"
    test -f "$original"
    rel="${original#"$src/"}"
    mkdir -p "$out/$dep/$(dirname "$rel")"
    rc=0
    diff -u --label "a/$rel" --label "b/$rel" "$backup" "$original" > "$out/$dep/$rel.patch" || rc=$?
    test "$rc" -le 1
  done < <(find "$src" -name '*.original' -type f -print0)
done
for build in whisper-private sherpa-aarch64; do
  test -f ".build/$build/CMakeCache.txt"
  grep -E '^(CMAKE_BUILD_TYPE|CMAKE_(C|CXX)_FLAGS[^:]*|BUILD_SHARED_LIBS|GGML_[^:]*|WHISPER_[^:]*|SHERPA_ONNX_[^:]*):' ".build/$build/CMakeCache.txt" > "$out/$build.options"
done
find .build/sherpa-aarch64/_deps -maxdepth 1 -type d -name '*-src' -printf '%f\n' | sort > "$out/sherpa-dependencies.txt"
find .build/sherpa-aarch64/_deps -type f \( -iname 'license*' -o -iname 'copying*' -o -iname 'notice*' -o -iname 'copyright*' -o -iname 'thirdpartynotices*' \) -printf '%P\n' | sort > "$out/sherpa-notices.txt"
sha256sum .build/whisper-private/liblingua-whisper.so .build/sherpa-aarch64/liblingua-tts.so > "$out/engine-sha256.txt"
echo "Inventory: $out"
find "$out" -type f -print | sort
