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

name="harbour-across-${version}-${release}-source"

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


# Preserve ONNX Runtime corresponding source and build evidence.
ort_audit="$(realpath "${ACROSS_ORT_AUDIT_ROOT:-$root/../across-upstream-audit}")"
ort_source="$ort_audit/onnxruntime-1.28.2"

test -d "$ort_source"
test -s "$ort_source/LICENSE"
test -s "$ort_source/ThirdPartyNotices.txt"
test -s "$ort_audit/onnxruntime-dependencies/manifest.json"
test -s "$ort_audit/evidence/build-recipe-revision.txt"

test "$(git -C "$ort_source" rev-parse HEAD)" = \
    "33ca9628233dc8f002435e868d4c2e9f82766ca1"

# Verify the selected dependency source archives before packaging.
python3 - "$ort_audit/onnxruntime-dependencies" <<'VERIFY'
import hashlib
import json
import sys
from pathlib import Path

root = Path(sys.argv[1])
items = json.loads((root / "manifest.json").read_text())

assert len(items) == 23
assert len({item["name"] for item in items}) == 23

for item in items:
    assert item["verified"], item["name"]
    filename = root / item["file"]

    sha1 = hashlib.sha1()
    sha256 = hashlib.sha256()

    with filename.open("rb") as f:
        while chunk := f.read(1024 * 1024):
            sha1.update(chunk)
            sha256.update(chunk)

    assert sha1.hexdigest() == item["expected_sha1"], filename
    assert sha256.hexdigest() == item["sha256"], filename

    print("Verified:", filename.name)

print("PASS: 23 ONNX Runtime dependency source archives")
VERIFY

capture_source "$ort_source" onnxruntime

mkdir -p "$dest/upstream/onnxruntime-dependencies"
cp -a "$ort_audit/onnxruntime-dependencies/." \
    "$dest/upstream/onnxruntime-dependencies/"

mkdir -p "$dest/provenance/onnxruntime"
cp -a "$ort_audit/evidence/." \
    "$dest/provenance/onnxruntime/"



capture_source "$root/.build/piper-aarch64-source" piper
capture_source "$root/.build/piper-aarch64-deps/espeak-ng" piper-espeak-ng
capture_source "$root/.build/piper-aarch64-deps/openjtalk" piper-openjtalk

# Independently generated shared eSpeak NG data.
espeak_revision="$(cat "$root/licensing/evidence/espeak-data/source-revision.txt")"

capture_source \
    "$root/.build/espeak-data-audit/espeak-ng-$espeak_revision" \
    espeak-shared-data

# Piper's locally fetched dependency sources.
capture_source \
    "$root/.build/piper-aarch64-deps/fetchcontent" \
    piper-fetchcontent



mkdir -p "$dest/provenance/piper"

find "$root/.build/piper-aarch64-local"     -name CMakeCache.txt -print0 |
while IFS= read -r -d '' cache; do
    relative="${cache#"$root/.build/piper-aarch64-local/"}"
    install -Dm644 "$cache" "$dest/provenance/piper/$relative"
done

sha256sum "$root/.build/piper-aarch64-local/"lib*.so     > "$dest/provenance/piper-binary-sha256.txt"


# Include the actual external adapter checkout's tracked build inputs,
# not just its revision and patch. Its scripts live outside Across.
mkdir -p "$dest/upstream/sherpa-build-integration"
(
    cd "$sherpa_root"
    git ls-files -z | tar --null -T - -cf -
) | tar -xf - -C "$dest/upstream/sherpa-build-integration"

# Record the actual release binary identity and build configuration.
rpm_path="$root/.build/rpmbuild-ui/RPMS/aarch64/harbour-across-${version}-${release}.aarch64.rpm"
test -s "$rpm_path"
sha256sum "$rpm_path" > "$dest/provenance/release-rpm-sha256.txt"

for build in sailfish-aarch64 ct2-aarch64 ocr-aarch64 espeak-data-audit; do
    if [[ -d "$root/.build/$build" ]]; then
        while IFS= read -r -d '' cache; do
            relative="${cache#"$root/.build/"}"
            install -Dm644 "$cache" "$dest/provenance/build-config/$relative"
        done < <(find "$root/.build/$build" -name CMakeCache.txt -print0)
    fi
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

STATUS: SOURCE REVIEW PENDING — NOT CLEARED FOR PUBLIC RELEASE

This archive contains application source, build scripts,
upstream source snapshots and available build provenance.

Outstanding requirements include:

- Final verification of ONNX Runtime dependency source coverage.
- Verification of ONNX Runtime source reconstruction.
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

echo "NOTICE: Corresponding-source review remains pending."
echo "Public binary distribution remains blocked."
