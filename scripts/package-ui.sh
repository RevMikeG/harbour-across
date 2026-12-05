#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu
test -s .build/sailfish-aarch64/app/bergamot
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
install -m755 .build/sailfish-aarch64/app/bergamot "$stage/$name/bergamot"
cp -a qml icons harbour-lingua.desktop "$stage/$name/"
src="$root/.build/bergamot"
while IFS= read -r -d '' f; do
  rel="${f#"$src"/}"
  install -Dm644 "$f" "$stage/$name/licenses/$rel"
done < <(find "$src" -type f \( -iname 'license*' -o -iname 'copying*' -o -iname 'notice*' \) -not -path '*/.git/*' -print0)
tar -czf "$top/SOURCES/$name.tar.gz" -C "$stage" "$name"
rpmbuild -bb --target aarch64 --define "_topdir $top" rpm/harbour-lingua-ui.spec
find "$top/RPMS" -name '*.rpm'
