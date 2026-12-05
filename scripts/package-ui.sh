#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu
test -s .build/sailfish-aarch64/app/bergamot
# Compile the wrapper as an upstream target so all Bergamot/Marian headers and
# compile definitions match the proven engine build. Reuse its Ninja link line.
upstream="$root/.build/bergamot/app/CMakeLists.txt"
if ! grep -Fq 'add_library(lingua-engine-wrapper OBJECT' "$upstream"; then
  cat >> "$upstream" <<'CMAKE'

add_library(lingua-engine-wrapper OBJECT "${LINGUA_APP_DIR}/engine.cpp")
target_link_libraries(lingua-engine-wrapper PRIVATE bergamot-translator)
CMAKE
fi
enginebuild="$root/.build/sailfish-aarch64"
cmake -S "$root/.build/bergamot" -B "$enginebuild" -DLINGUA_APP_DIR="$root/app"
cmake --build "$enginebuild" --target lingua-engine-wrapper --parallel 2
obj="$(find "$enginebuild/app/CMakeFiles/lingua-engine-wrapper.dir" -name 'engine.cpp.o' -print -quit)"
test -s "$obj"
# Extract the exact static dependency order from the existing CLI link command.
linkline="$(ninja -C "$enginebuild" -t commands app/bergamot | tail -1)"
libs=""
for token in $linkline; do
  case "$token" in
    *.a) case "$token" in /*) libs="$libs $token";; *) libs="$libs $enginebuild/$token";; esac;;
    -l*|-pthread) libs="$libs $token";;
    *.so|*.so.*) case "$token" in /*) libs="$libs $token";; *) libs="$libs $enginebuild/$token";; esac;;
  esac
done
test -n "$libs"
mkdir -p .build/ui
cd .build/ui
qmake "$root/app/harbour-lingua.pro" "LINGUA_ENGINE_OBJECT=$obj" "LINGUA_ENGINE_LIBS=$libs"
make -j2
cd "$root"
name=harbour-lingua-0.1.0
stage="$root/.build/package-ui"
top="$root/.build/rpmbuild-ui"
mkdir -p "$stage/$name/licenses" "$top"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}
install -m755 .build/ui/harbour-lingua "$stage/$name/harbour-lingua"
install -m755 .build/sailfish-aarch64/app/bergamot "$stage/$name/bergamot"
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
