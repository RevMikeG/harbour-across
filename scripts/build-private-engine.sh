#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu
# Keep the GUI free of Bergamot symbols. Build an isolated PIC shared library.
upstream="$root/.build/bergamot/app/CMakeLists.txt"
if ! grep -Fq 'add_library(lingua-engine-private SHARED' "$upstream"; then
  cat >> "$upstream" <<'CMAKE'

add_library(lingua-engine-private SHARED "${LINGUA_APP_DIR}/engine.cpp")
target_link_libraries(lingua-engine-private PRIVATE bergamot-translator)
set_target_properties(lingua-engine-private PROPERTIES OUTPUT_NAME lingua-engine CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
target_link_options(lingua-engine-private PRIVATE "-Wl,--version-script=${LINGUA_APP_DIR}/engine.exports" "-Wl,--exclude-libs,ALL" "-Wl,-Bsymbolic-functions" "-Wl,--no-undefined")
set_property(TARGET lingua-engine-private APPEND PROPERTY LINK_DEPENDS "${LINGUA_APP_DIR}/engine.exports")
CMAKE
fi
enginebuild="$root/.build/sailfish-aarch64"
cmake -S "$root/.build/bergamot" -B "$enginebuild" -DLINGUA_APP_DIR="$root/app" -DCMAKE_POSITION_INDEPENDENT_CODE=ON
cmake --build "$enginebuild" --target lingua-engine-private --parallel 2
test -s "$enginebuild/app/liblingua-engine.so"
