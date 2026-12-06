#!/usr/bin/env bash

# Prepare an internal source snapshot.
# Public release remains blocked pending complete source review.

set -euo pipefail
cd "$(dirname "$0")/.."

root="$PWD"
sherpa_root="$(realpath "${ACROSS_SHERPA_ROOT:-$root}")"
out="$root/.build/release"

version="$(awk '/^Version:/ {print $2}' rpm/harbour-across-ui.spec)"
release="$(awk '/^Release:/ {print $2}' rpm/harbour-across-ui.spec)"

name="harbour-across-${version}-${release}-source-INCOMPLETE"

mkdir -p "$out"

stage="$(mktemp -d "$out/source.XXXXXX")"
trap 'rm -rf "$stage"' EXIT

dest="$stage/$name"

mkdir -p "$dest"/{upstream,provenance}

# Capture tracked application files, including current local changes.
git ls-files -z | tar --null -T - -cf - \
  | tar -xf - -C "$dest"

# Include new licensing documentation before it is committed.
install -Dm644 docs/distribution-licensing.md \
  "$dest/docs/distribution-licensing.md"

git rev-parse HEAD > "$dest/provenance/application-revision.txt"
git diff HEAD --binary > "$dest/provenance/application.patch"

capture_source() {
    local source="$1"
    local target="$2"

    test -d "$source"

    echo "Capturing: $target"

    mkdir -p "$dest/upstream/$target"

    tar --exclude=.git \
        --exclude='*/.git' \
        -cf - -C "$source" . \
      | tar -xf - -C "$dest/upstream/$target"

    if [[ -e "$source/.git" ]]; then
        {
            git -C "$source" rev-parse HEAD
            git -C "$source" submodule status --recursive
            git -C "$source" status --short
        } > "$dest/provenance/${target//\//_}.txt"

        git -C "$source" diff HEAD --binary \
          > "$dest/provenance/${target//\//_}.patch"
    fi
}

for dep in \
    bergamot \
    ctranslate2 \
    ct2-sentencepiece \
    ocr-leptonica \
    ocr-tesseract \
    harbour-src \
    whisper.cpp
do
    capture_source "$root/.build/$dep" "$dep"
done

capture_source \
    "$sherpa_root/.build/sherpa-onnx" \
    sherpa-onnx

for dep in "$sherpa_root/.build/sherpa-aarch64/_deps/"*-src
do
    test -d "$dep"
    base="$(basename "$dep")"

    # This is a binary dependency, not corresponding source.
    if [[ "$base" == "onnxruntime-src" ]]; then
        continue
    fi

    capture_source "$dep" "sherpa-deps/$base"
done

echo "Capturing build provenance"

git -C "$sherpa_root" rev-parse HEAD \
    > "$dest/provenance/sherpa-checkout-revision.txt"

git -C "$sherpa_root" diff HEAD --binary \
    > "$dest/provenance/sherpa-checkout.patch"

for build in whisper-private sherpa-aarch64
do
    buildroot="$root"

    if [[ "$build" == "sherpa-aarch64" ]]; then
        buildroot="$sherpa_root"
    fi

    if [[ -f "$buildroot/.build/$build/CMakeCache.txt" ]]; then
        cp "$buildroot/.build/$build/CMakeCache.txt" \
          "$dest/provenance/$build-CMakeCache.txt"
    fi
done

sha256sum \
    "$root/.build/sailfish-aarch64/app/liblingua-engine.so" \
    "$root/.build/ct2-aarch64/liblingua-ct2.so" \
    "$root/.build/ocr-aarch64/liblingua-ocr.so" \
    "$root/.build/whisper-private/liblingua-whisper.so" \
    "$sherpa_root/.build/sherpa-aarch64/liblingua-tts.so" \
    "$sherpa_root/.build/sherpa-aarch64/_deps/onnxruntime-src/lib/libonnxruntime.a" \
    > "$dest/provenance/binary-sha256.txt"

cat > "$dest/SOURCE-STATUS.txt" <<'STATUS'
Across internal development source snapshot.

STATUS: INCOMPLETE — NOT CLEARED FOR PUBLIC RELEASE

This archive contains application source, build scripts,
upstream source snapshots and available build provenance.

Outstanding requirements include:

- ONNX Runtime 1.28.2 corresponding source.
- ONNX Runtime third-party notices and build provenance.
- Complete combined-work licence compatibility review.
- Verification of source reconstruction and build instructions.
- Final model licensing and attribution review.

The existing precompiled ONNX Runtime dependency is not
included as a substitute for its corresponding source.

Third-party source retains its respective upstream licences.
Model weights are separately licensed and are not included.
STATUS

(
    cd "$dest"
    find . -type f ! -name SHA256SUMS -print0 \
      | sort -z \
      | xargs -0 sha256sum > SHA256SUMS
)

echo "Creating source archive"

tar -czf "$out/$name.tar.gz" -C "$stage" "$name"

sha256sum "$out/$name.tar.gz" \
    > "$out/$name.tar.gz.sha256"

echo "=== SOURCE SNAPSHOT CREATED ==="
ls -lh "$out/$name.tar.gz"
cat "$out/$name.tar.gz.sha256"

echo "WARNING: Source snapshot is incomplete."
echo "Public binary distribution remains blocked."
