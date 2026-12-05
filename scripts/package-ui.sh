#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu
test -s .build/sailfish-aarch64/app/bergamot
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
mkdir -p .build/ui
cd .build/ui
qmake "$root/app/harbour-lingua.pro"
make -j2
cd "$root"
name=harbour-lingua-0.1.0
stage="$root/.build/package-ui"
top="$root/.build/rpmbuild-ui"
mkdir -p "$stage/$name/licenses" "$top"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}
install -m755 .build/ui/harbour-lingua "$stage/$name/harbour-lingua"
install -m755 "$enginebuild/app/liblingua-engine.so" "$stage/$name/liblingua-engine.so"
cp -a qml icons harbour-lingua.desktop "$stage/$name/"
# Raster launcher assets are generated from the checked-in design before packaging.
for size in 86 108 128 172; do
  test -s "$stage/$name/icons/$size.png"
done
src="$root/.build/bergamot"
while IFS= read -r -d '' f; do
  rel="${f#"$src"/}"
  install -Dm644 "$f" "$stage/$name/licenses/$rel"
done < <(find "$src" -type f \( -iname 'license*' -o -iname 'copying*' -o -iname 'notice*' \) -not -path '*/.git/*' -print0)
tar -czf "$top/SOURCES/$name.tar.gz" -C "$stage" "$name"
rpmbuild -bb --target aarch64 --define "_topdir $top" rpm/harbour-lingua-ui.spec
find "$top/RPMS" -name '*.rpm'
