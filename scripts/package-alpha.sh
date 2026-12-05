#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
engine="$root/.build/sailfish-aarch64/app/bergamot"
src="$root/.build/bergamot"
test -s "$engine"
stage="$root/.build/package"
top="$root/.build/rpmbuild"
name=harbour-lingua-0.0.1
mkdir -p "$stage/$name/licenses" "$top"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}
install -m755 "$engine" "$stage/$name/bergamot"
while IFS= read -r -d '' f; do
  rel="${f#"$src"/}"
  install -Dm644 "$f" "$stage/$name/licenses/$rel"
done < <(find "$src" -type f \( -iname 'license*' -o -iname 'copying*' -o -iname 'notice*' \) -not -path '*/.git/*' -print0)
tar -czf "$top/SOURCES/$name.tar.gz" -C "$stage" "$name"
cp rpm/harbour-lingua.spec "$top/SPECS/"
rpmbuild -bb --target aarch64 --define "_topdir $top" "$top/SPECS/harbour-lingua.spec"
find "$top/RPMS" -name '*.rpm'
