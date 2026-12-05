#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
src="$root/.build/bergamot"
build="$root/.build/sailfish-aarch64"
cd "$root"
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu || { echo "Run inside the Sailfish aarch64 build shell"; exit 1; }
test -f "$src/CMakeLists.txt" || { echo "Prepare upstream sources on the host first"; exit 1; }
# Scratchbox2 already exposes a verified ARM64 compiler. Avoid Marian's try_run probe.
archfile="$src/3rd_party/marian-dev/CMakeLists.txt"
if grep -Fxq 'target_architecture(CMAKE_TARGET_ARCHITECTURES)' "$archfile"; then
  sed -i 's/^target_architecture(CMAKE_TARGET_ARCHITECTURES)$/set(CMAKE_TARGET_ARCHITECTURES armv8)/' "$archfile"
fi
grep -Fxq 'set(CMAKE_TARGET_ARCHITECTURES armv8)' "$archfile"
cmake -S "$src" -B "$build" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCOMPILE_CPU=ON -DCOMPILE_CUDA=OFF -DCOMPILE_WASM=OFF \
  -DCOMPILE_TESTS=OFF -DCOMPILE_LIBRARY_ONLY=ON \
  -DUSE_RUY=ON -DUSE_RUY_SGEMM=ON -DUSE_ONNX_SGEMM=OFF \
  -DUSE_MKL=OFF -DUSE_NCCL=OFF -DUSE_MPI=OFF \
  -DUSE_DOXYGEN=OFF -DGIT_SUBMODULE=OFF "$@"
cmake --build "$build" --parallel "${BUILD_JOBS:-2}"
test -f "$build/app/bergamot"
