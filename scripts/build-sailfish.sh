#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
src="$root/.build/bergamot"
build="$root/.build/sailfish-aarch64"
cd "$root"
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu || { echo "Run inside the Sailfish aarch64 build shell"; exit 1; }
test -f "$src/CMakeLists.txt" || { echo "Prepare upstream sources on the host first"; exit 1; }
cmake -S "$src" -B "$build" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCOMPILE_CPU=ON -DCOMPILE_CUDA=OFF -DCOMPILE_WASM=OFF \
  -DCOMPILE_TESTS=OFF -DCOMPILE_LIBRARY_ONLY=ON \
  -DUSE_RUY=ON -DUSE_RUY_SGEMM=ON -DUSE_ONNX_SGEMM=OFF \
  -DUSE_MKL=OFF -DUSE_NCCL=OFF -DUSE_MPI=OFF \
  -DUSE_DOXYGEN=OFF -DGIT_SUBMODULE=OFF "$@"
cmake --build "$build" --parallel "${BUILD_JOBS:-2}"
test -f "$build/app/bergamot"
