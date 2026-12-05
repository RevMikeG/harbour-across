#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
src="$root/.build/bergamot"
mkdir -p "$root/.build"
if [ ! -d "$src/.git" ]; then
  git clone https://github.com/browsermt/bergamot-translator.git "$src"
fi
git -C "$src" fetch origin
git -C "$src" checkout --detach 9271618
git -C "$src" submodule update --init --recursive
cmake -S "$src" -B "$root/.build/engine" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCOMPILE_CPU=ON \
  -DCOMPILE_CUDA=OFF -DCOMPILE_WASM=OFF \
  -DCOMPILE_TESTS=OFF -DCOMPILE_LIBRARY_ONLY=ON \
  -DUSE_MKL=OFF -DUSE_NCCL=OFF -DUSE_MPI=OFF \
  -DUSE_DOXYGEN=OFF -DGIT_SUBMODULE=OFF "$@"
cmake --build "$root/.build/engine" --parallel "${BUILD_JOBS:-2}"
file "$root/.build/engine/app/bergamot"
