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
# Replace PCRE2 shared-library cache entries with the private static archive.
prefix="$root/.build/harbour-prefix"
test -s "$prefix/lib/libpcre2-8.a"
args=()
while IFS= read -r entry; do
  key="${entry%%:*}"
  val="${entry#*=}"
  if [[ "$val" == *libpcre2-8.so* ]]; then
    args+=("-D$key:FILEPATH=$prefix/lib/libpcre2-8.a")
  fi
done < "$enginebuild/CMakeCache.txt"
# Also direct pkg-config and CMake discovery toward the private build.
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig:${PKG_CONFIG_PATH:-}"
cmake -S "$root/.build/bergamot" -B "$enginebuild" -DLINGUA_APP_DIR="$root/app" -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_PREFIX_PATH="$prefix" -DCMAKE_LIBRARY_PATH="$prefix/lib" "${args[@]}"

cmake --build "$enginebuild" --target lingua-engine-private --parallel 2
test -s "$enginebuild/app/liblingua-engine.so"
