#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu
test -f .build/whisper.cpp/CMakeLists.txt
cmake -S experiments/whisper -B .build/whisper-private -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build .build/whisper-private --target lingua-whisper --parallel 2
test -s .build/whisper-private/liblingua-whisper.so
