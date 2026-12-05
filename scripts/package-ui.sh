#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu
enginebuild="$root/.build/sailfish-aarch64"
if [[ "${LINGUA_REBUILD_ENGINE:-0}" == 1 || ! -s "$enginebuild/app/liblingua-engine.so" ]]; then
  bash scripts/build-private-engine.sh
else
  echo "Reusing compiled private Bergamot library (set LINGUA_REBUILD_ENGINE=1 to rebuild)"
fi
test -s "$enginebuild/app/liblingua-engine.so"
bash scripts/build-ct2-probe.sh
test -s "$root/.build/ocr-aarch64/liblingua-ocr.so" || bash scripts/build-ocr-probe.sh
test -s "$root/.build/ocr-checksums/sha256.txt" || { echo "Run bash scripts/prepare-ocr-checksums.sh on the host first"; exit 1; }
test -s "$root/.build/picotts-import/third_party/picotts/lib/picoapi.c" || { echo "Run bash scripts/fetch-picotts.sh on the host first"; exit 1; }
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
install -m755 "$root/.build/ct2-aarch64/liblingua-ct2.so" "$stage/$name/liblingua-ct2.so"
install -m755 "$root/.build/ocr-aarch64/liblingua-ocr.so" "$stage/$name/liblingua-ocr.so"
for dep in ctranslate2 ct2-sentencepiece ocr-leptonica ocr-tesseract; do
  while IFS= read -r -d '' f; do
    rel="$(realpath --relative-to="$root/.build/$dep" "$f")"
    install -Dm644 "$f" "$stage/$name/licenses/$dep/$rel"
  done < <(find "$root/.build/$dep" -type f \( -iname 'license*' -o -iname 'copying*' -o -iname 'notice*' \) -not -path '*/.git/*' -print0)
done
cp -a qml icons harbour-lingua.desktop "$stage/$name/"
mkdir -p "$stage/$name/assets/picotts" "$stage/$name/licenses/picotts"
cp -a "$root/.build/picotts-import/assets/picotts/voices" "$stage/$name/assets/picotts/"
for notice in COPYING NOTICE UPSTREAM-README.md UPSTREAM-REVISION; do
  install -m644 "$root/.build/picotts-import/third_party/picotts/$notice" "$stage/$name/licenses/picotts/$notice"
done
install -m644 "$root/.build/ocr-checksums/sha256.txt" "$stage/$name/ocr-sha256.txt"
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
