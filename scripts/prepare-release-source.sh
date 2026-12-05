#!/usr/bin/env bash
# Capture the actual build-time source trees, including local upstream patches.
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
out="$root/.build/release"
mkdir -p "$out"
stage="$(mktemp -d "$out/source.XXXXXX")"
trap 'rm -rf "$stage"' EXIT
name=harbour-lingua-0.2.0-source
mkdir -p "$stage/$name/upstream"
git archive HEAD | tar -xf - -C "$stage/$name"
git rev-parse HEAD > "$stage/$name/SOURCE-REVISION"
for dep in bergamot ctranslate2 ct2-sentencepiece ocr-leptonica ocr-tesseract harbour-src; do
  test -d "$root/.build/$dep"
  # Preserve local build-time source changes, including nested submodules.
  tar --exclude=.git --exclude='*/.git' -cf - -C "$root/.build" "$dep" | tar -xf - -C "$stage/$name/upstream"
done
for dep in bergamot ctranslate2 ct2-sentencepiece ocr-leptonica ocr-tesseract harbour-src/*; do
  for dir in "$root/.build"/$dep; do
    if [[ -e "$dir/.git" ]]; then
      printf '\n%s\n' "$dir" >> "$stage/$name/UPSTREAM-REVISIONS"
      git -C "$dir" rev-parse HEAD >> "$stage/$name/UPSTREAM-REVISIONS"
      git -C "$dir" submodule status --recursive >> "$stage/$name/UPSTREAM-REVISIONS"
      git -C "$dir" status --short >> "$stage/$name/UPSTREAM-REVISIONS"
    fi
  done
done
cat > "$stage/$name/SOURCE-README.txt" <<'EOF'
This archive contains the release application source, build scripts and snapshots
of the upstream source trees used by the build, including local modifications.
For a source-based build, copy the upstream directories to .build/ in the
application checkout before running the SDK build scripts. See README.md.
Third-party source retains its own licences. Model weights are distributed separately.
EOF
tar -czf "$out/$name.tar.gz" -C "$stage" "$name"
echo "$out/$name.tar.gz"
