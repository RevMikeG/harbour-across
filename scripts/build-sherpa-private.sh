#!/usr/bin/env bash
# Candidate clean build; run only in a separate checkout.
set -euo pipefail
cd "$(dirname "$0")/.."
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu
test -f .build/sherpa-onnx/CMakeLists.txt
build=.build/sherpa-aarch64
if [[ -e "$build/liblingua-tts.so" ]]; then echo "Refusing to overwrite existing TTS binary" >&2; exit 1; fi
# Install a configure-time hook immediately after FetchContent populates Eigen.
# This runs before add_subdirectory, including on a genuinely fresh build.
recipe=.build/sherpa-onnx/cmake/eigen.cmake
marker='# Lingua: patch Eigen before configuration'
if ! grep -Fq "$marker" "$recipe"; then
  test "$(grep -Fc '  add_subdirectory(' "$recipe")" = 1
  awk '/^  add_subdirectory\(/ {print "  # Lingua: patch Eigen before configuration"; print "  include(\"\${CMAKE_CURRENT_LIST_DIR}/../../../patches/speech/apply-eigen.cmake\")"} {print}' "$recipe" > "$recipe.tmp"
  mv "$recipe.tmp" "$recipe"
fi

configure() {
  cmake -S .build/sherpa-onnx -B "$build" -G Ninja \
    -DBUILD_SHARED_LIBS=OFF \
    -DSHERPA_ONNX_ENABLE_C_API=ON -DSHERPA_ONNX_ENABLE_TTS=ON \
    -DSHERPA_ONNX_ENABLE_CHECK=OFF -DSHERPA_ONNX_ENABLE_TESTS=OFF \
    -DSHERPA_ONNX_ENABLE_PYTHON=OFF -DSHERPA_ONNX_ENABLE_JNI=OFF \
    -DSHERPA_ONNX_ENABLE_GPU=OFF \
    -DSHERPA_ONNX_ENABLE_BINARY=ON -DSHERPA_ONNX_BUILD_C_API_EXAMPLES=ON \
    -DSHERPA_ONNX_ENABLE_PORTAUDIO=ON -DSHERPA_ONNX_ENABLE_WEBSOCKET=ON \
    -DSHERPA_ONNX_ENABLE_SPEAKER_DIARIZATION=ON \
    -DSHERPA_ONNX_LINK_LIBSTDCPP_STATICALLY=ON \
    -DSHERPA_ONNX_USE_PRE_INSTALLED_ONNXRUNTIME_IF_AVAILABLE=ON
}
apply_dep() {
  local dep="$1" src="$build/_deps/$1-src" patchfile="$PWD/patches/speech/$1.patch"
  if [[ ! -d "$src" ]]; then return 0; fi
  if patch --dry-run -R -d "$src" -p1 < "$patchfile" >/dev/null 2>&1; then return 0; fi
  patch -d "$src" -p1 < "$patchfile"
}
# Existing partially downloaded sources are patched before retrying.
apply_dep eigen
apply_dep kissfft
configure
test -d "$build/_deps/eigen-src"
test -d "$build/_deps/kissfft-src"
apply_dep eigen
apply_dep kissfft
configure
cmake --build "$build" --target lingua-tts --parallel 2
test -s "$build/liblingua-tts.so"
readelf -d "$build/liblingua-tts.so"
if readelf -d "$build/liblingua-tts.so" | grep -q 'NEEDED.*libmvec'; then exit 1; fi
