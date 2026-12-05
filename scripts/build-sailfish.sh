#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
src="$root/.build/bergamot"
build="$root/.build/sailfish-aarch64"
cd "$root"
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu || { echo "Run inside the Sailfish aarch64 build shell"; exit 1; }
test -f "$src/CMakeLists.txt" || { echo "Prepare upstream sources on the host first"; exit 1; }
# Sources and all submodules are prepared on the host.
# Restore normal architecture detection (the trace identified Git as the stall).
archfile="$src/3rd_party/marian-dev/CMakeLists.txt"
sed -i 's/^set(CMAKE_TARGET_ARCHITECTURES armv8)$/target_architecture(CMAKE_TARGET_ARCHITECTURES)/' "$archfile"
# Disable only the redundant submodule update. CMake accepts a no-op function
# with the same arguments, so the original closing parenthesis is preserved.
if grep -Fq 'execute_process(COMMAND git submodule update --init --recursive --no-fetch' "$archfile"; then
  sed -i 's/execute_process(COMMAND git submodule update --init --recursive --no-fetch/lingua_skip_submodule_update(COMMAND git submodule update --init --recursive --no-fetch/' "$archfile"
  sed -i '1i function(lingua_skip_submodule_update)\nendfunction()' "$archfile"
fi
# Marian's version header must not invoke Git inside Scratchbox2.
revision_cmake="$src/3rd_party/marian-dev/src/CMakeLists.txt"
if grep -q 'COMMAND git log -1' "$revision_cmake"; then
  sed -i '/COMMAND git log -1/c\  COMMAND ${CMAKE_COMMAND} -E echo "#define GIT_REVISION \\"2781d735d\\"" > ${CMAKE_CURRENT_SOURCE_DIR}/common/git_revision.h' "$revision_cmake"
fi
cmake -S "$src" -B "$build" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_ARCH=armv8-a -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=aarch64 \
  -DCOMPILE_CPU=ON -DCOMPILE_CUDA=OFF -DCOMPILE_WASM=OFF \
  -DCOMPILE_TESTS=OFF -DCOMPILE_LIBRARY_ONLY=ON \
  -DUSE_RUY=ON -DUSE_RUY_SGEMM=ON -DUSE_ONNX_SGEMM=OFF \
  -DUSE_MKL=OFF -DUSE_NCCL=OFF -DUSE_MPI=OFF \
  -DUSE_DOXYGEN=OFF -DGIT_SUBMODULE=OFF "$@"
cmake --build "$build" --parallel "${BUILD_JOBS:-2}"
test -f "$build/app/bergamot"
