#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"

if [[ "${ACROSS_DEVELOPMENT_BUILD:-0}" == 1 ]]; then
    echo "WARNING: INTERNAL DEVELOPMENT BUILD"
    echo "Not cleared for public distribution"
else
    python3 scripts/validate-release-catalogue.py

    if [[ "${ACROSS_INTERNAL_PRODUCTION_TEST:-0}" != 1 ]]; then
        echo "RELEASE BLOCKED: Outstanding source and licensing obligations" >&2
        exit 1
    fi
    echo "WARNING: INTERNAL PRODUCTION-MODE TEST ONLY; NOT FOR PUBLIC DISTRIBUTION"
fi

sherpa_root="${ACROSS_SHERPA_ROOT:-$root}"
sherpa_root="$(realpath "$sherpa_root")"

test -s "$sherpa_root/.build/sherpa-aarch64/liblingua-tts.so"
test -s "$sherpa_root/.build/sherpa-onnx/LICENSE"

# ONNX Runtime licence and third-party notices are mandatory.
test -s "$root/licenses/onnxruntime/LICENSE"
test -s "$root/licenses/onnxruntime/ThirdPartyNotices.txt"
test -s "$root/licenses/leptonica/LICENSE"



# Independently generated shared eSpeak NG data.
espeak_data="$root/.build/espeak-data-audit/build-native/espeak-ng-data"
espeak_evidence="$root/licensing/evidence/espeak-data"

test -d "$espeak_data"
test -s "$espeak_evidence/sha256.txt"

for notice in COPYING COPYING.APACHE COPYING.BSD2 COPYING.UCD; do
    test -s "$espeak_evidence/$notice"
done

if [[ -n "$(find "$espeak_data" ! -type f ! -type d -print -quit)" ]]; then
    echo "Unexpected shared eSpeak data file type" >&2
    exit 1
fi

(
    cd "$espeak_data"
    sha256sum --quiet -c "$espeak_evidence/sha256.txt"

    diff -u <(
        LC_ALL=C sort "$espeak_evidence/sha256.txt"
    ) <(
        find . -type f -print0 |
        xargs -0 sha256sum |
        LC_ALL=C sort
    )
)

echo "PASS: Shared eSpeak NG data verified"

# Native Piper development engine.
piper_build="$root/.build/piper-aarch64-local"
piper_evidence="$root/licensing/evidence/piper"
piper_data="$piper_build/espeak_ng-install/share/espeak-ng-data"

test -s "$piper_build/libpiper.so"
test -s "$piper_build/libacross-piper.so"
test -s "$piper_evidence/libraries.sha256"
test -s "$piper_evidence/data.sha256"
test -s "$piper_evidence/notices/piper/COPYING"

(
    cd "$piper_build"
    if [[ "${ACROSS_LOCAL_REBUILD:-0}" == 1 && "${ACROSS_INTERNAL_PRODUCTION_TEST:-0}" == 1 ]]; then
        echo "LOCAL TEST BUILD: recording locally rebuilt Piper hashes; not original release binaries"
        mkdir -p "$root/.build/local-build-evidence"
        sha256sum libpiper.so libacross-piper.so > "$root/.build/local-build-evidence/piper-libraries.sha256"
        for lib in libpiper.so libacross-piper.so; do
            readelf -h "$lib" | grep -q AArch64
        done
    else
        sha256sum --quiet -c "$piper_evidence/libraries.sha256"
    fi
)

if [[ -n "$(find "$piper_data" ! -type f ! -type d -print -quit)" ]]; then
    echo "Unexpected Piper data file type" >&2
    exit 1
fi

(
    cd "$piper_data"

    sha256sum --quiet -c "$piper_evidence/data.sha256"

    diff -u <(
        LC_ALL=C sort "$piper_evidence/data.sha256"
    ) <(
        find . -type f -print0 |
        xargs -0 sha256sum |
        LC_ALL=C sort
    )
)

test "$(nm -D --defined-only "$piper_build/libpiper.so" | wc -l)" -eq 7

echo "PASS: Native Piper libraries and data verified"
# Reuse the same pinned PIC eSpeak static build used by Piper.
bash "$root/scripts/build-espeak-fallback.sh"



echo "Sherpa build source: $sherpa_root"
sha256sum "$sherpa_root/.build/sherpa-aarch64/liblingua-tts.so"

test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu
enginebuild="$root/.build/sailfish-aarch64"
bash scripts/build-harbour-deps.sh
if [[ "${LINGUA_REBUILD_ENGINE:-0}" == 1 || ! -s "$enginebuild/app/liblingua-engine.so" ]] || readelf -d "$enginebuild/app/liblingua-engine.so" | grep -F "libpcre2-8.so" >/dev/null; then
  bash scripts/build-private-engine.sh
else
  echo "Reusing compiled private Bergamot library (set LINGUA_REBUILD_ENGINE=1 to rebuild)"
fi
test -s "$enginebuild/app/liblingua-engine.so"
bash scripts/build-ct2-probe.sh
if [[ ! -s "$root/.build/ocr-aarch64/liblingua-ocr.so" ]] || readelf -d "$root/.build/ocr-aarch64/liblingua-ocr.so" | grep -F "libarchive.so" >/dev/null; then bash scripts/build-ocr-probe.sh; fi
test -s "$root/.build/ocr-checksums/sha256.txt" || { echo "Run bash scripts/prepare-ocr-checksums.sh on the host first"; exit 1; }
mode=production
if [[ "${ACROSS_DEVELOPMENT_BUILD:-0}" == 1 ]]; then mode=development; fi
if [[ -d .build/ui && "$(cat .build/ui/.across-build-mode 2>/dev/null || true)" != "$mode" ]]; then
    rm -rf .build/ui
fi
mkdir -p .build/ui
printf '%s\n' "$mode" > .build/ui/.across-build-mode
cd .build/ui
python3 "$root/scripts/generate-voice-allowlist.py"
python3 "$root/scripts/generate-voice-identities.py"
python3 "$root/scripts/generate-translation-allowlist.py"
python3 "$root/scripts/generate-translation-mappings.py"

if [[ "${ACROSS_DEVELOPMENT_BUILD:-0}" == 1 ]]; then
    qmake "$root/app/harbour-across.pro" "DEFINES+=ACROSS_INTERNAL_DEVELOPMENT"
else
    qmake "$root/app/harbour-across.pro"
fi

# Check the generated link dependencies before invoking make.
grep -F "$root/.build/harbour-prefix/lib/libarchive.a" Makefile >/dev/null || { echo "Private archive path missing from generated Makefile" >&2; exit 1; }
# qmake does not always relink an existing executable when LIBS changes.
# The WebView plugin must remain a runtime-only QML import, not an ELF dependency.
forbidden_ui_deps='NEEDED.*(libarchive\.so|libqt5embedwidget\.so|libsailfishwebengine\.so|libxul\.so|libmozglue\.so)'
if [[ -s harbour-across ]] && readelf -d harbour-across | grep -E "$forbidden_ui_deps" >/dev/null; then
  echo "Relinking UI without obsolete shared dependencies"
  rm -f harbour-across
fi
make -j2
if readelf -d harbour-across | grep -E "$forbidden_ui_deps"; then
  echo "Unexpected direct Gecko or archive dependency in UI executable" >&2
  exit 1
fi
echo "PASS: UI executable has no direct Gecko or shared libarchive dependency"
cd "$root"
version="$(awk '/^Version:/ {print $2}' rpm/harbour-across-ui.spec)"
name="harbour-across-$version"
stage="$root/.build/package-ui"
top="$root/.build/rpmbuild-ui"
rm -rf "$stage/$name"
mkdir -p "$stage/$name/licenses" "$top"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}
install -Dm644 LICENSE "$stage/$name/licenses/Across/LICENSE"
install -Dm644 COPYRIGHT "$stage/$name/licenses/Across/COPYRIGHT"
install -Dm644 "$root/licenses/icon/ATTRIBUTION.txt" "$stage/$name/licenses/icon/ATTRIBUTION.txt"

# Preserve Leptonica's upstream redistribution notice.
install -Dm644 \
  "$root/licenses/leptonica/LICENSE" \
  "$stage/$name/licenses/leptonica/LICENSE"


# Preserve notices from the statically linked ONNX Runtime.
install -Dm644 \
  "$root/licenses/onnxruntime/LICENSE" \
  "$stage/$name/licenses/onnxruntime/LICENSE"

install -Dm644 \
  "$root/licenses/onnxruntime/ThirdPartyNotices.txt" \
  "$stage/$name/licenses/onnxruntime/ThirdPartyNotices.txt"

install -m755 .build/ui/harbour-across "$stage/$name/harbour-across"
install -m755 "$enginebuild/app/liblingua-engine.so" "$stage/$name/libacross-engine.so"
install -m755 "$root/.build/ct2-aarch64/liblingua-ct2.so" "$stage/$name/libacross-ct2.so"
install -m755 "$root/.build/ocr-aarch64/liblingua-ocr.so" "$stage/$name/libacross-ocr.so"
for dep in ctranslate2 ct2-sentencepiece ocr-leptonica ocr-tesseract harbour-src; do
  while IFS= read -r -d '' f; do
    rel="$(realpath --relative-to="$root/.build/$dep" "$f")"
    install -Dm644 "$f" "$stage/$name/licenses/$dep/$rel"
  done < <(find "$root/.build/$dep" -type f \( -iname 'license*' -o -iname 'copying*' -o -iname 'notice*' -o -iname 'licence*' -o -iname 'copyright*' -o -iname 'authors*' -o -iname 'patents*' -o -iname 'legal*' \) -not -path '*/.git/*' -print0)
done
# zlib's licence is also embedded in the public header.
install -Dm644 "$root/.build/harbour-src/zlib/zlib.h" "$stage/$name/licenses/harbour-src/zlib/zlib.h"
cp -a qml icons harbour-across.desktop "$stage/$name/"

# Package one verified shared phonemization data installation.
cp -a "$espeak_data" "$stage/$name/espeak-ng-data"

for notice in COPYING COPYING.APACHE COPYING.BSD2 COPYING.UCD; do
    install -Dm644 "$espeak_evidence/$notice" \
        "$stage/$name/licenses/espeak-data/$notice"
done

for document in source-revision.txt sha256.txt; do
    install -Dm644 "$espeak_evidence/$document" \
        "$stage/$name/licenses/espeak-data/$document"
done


install -Dm644 assets/tts-voices.json \
  "$stage/$name/tts-voices.json"

install -Dm644 assets/tts-legacy-voices.json \
  "$stage/$name/tts-legacy-voices.json"





# Native Piper engine and Across adapter.
install -Dm755 \
    "$piper_build/libpiper.so" \
    "$stage/$name/libpiper.so"

install -Dm755 \
    "$piper_build/libacross-piper.so" \
    "$stage/$name/libacross-piper.so"
install -Dm755 "$root/.build/piper-aarch64-local/libacross-espeak.so" \
    "$stage/$name/libacross-espeak.so"

cp -a "$piper_data" \
    "$stage/$name/piper-espeak-ng-data"

mkdir -p "$stage/$name/licenses/piper"

cp -a "$piper_evidence/notices" \
    "$stage/$name/licenses/piper/"

for document in libraries.sha256 data.sha256 exports.txt dynamic-dependencies.txt; do
    if [[ "$document" == libraries.sha256 && "${ACROSS_LOCAL_REBUILD:-0}" == 1 && "${ACROSS_INTERNAL_PRODUCTION_TEST:-0}" == 1 ]]; then
        install -Dm644 "$root/.build/local-build-evidence/piper-libraries.sha256" "$stage/$name/licenses/piper/$document"
    else
        install -Dm644 "$piper_evidence/$document" "$stage/$name/licenses/piper/$document"
    fi
done

# Private neural TTS engine
install -Dm755 \
  "$sherpa_root/.build/sherpa-aarch64/liblingua-tts.so" \
  "$stage/$name/libacross-tts.so"

install -Dm644 \
  "$sherpa_root/.build/sherpa-onnx/LICENSE" \
  "$stage/$name/licenses/sherpa-onnx/LICENSE"

# Preserve notices from fetched speech dependencies, including transitive licences.
for dep in "$sherpa_root/.build/sherpa-aarch64/_deps/"*-src; do
  test -d "$dep"
  while IFS= read -r -d '' f; do
    rel="${f#"$dep"/}"
    install -Dm644 "$f" "$stage/$name/licenses/sherpa-deps/$(basename "$dep")/$rel"
  done < <(find "$dep" -type f \( -iname 'license*' -o -iname 'copying*' -o -iname 'notice*' -o -iname 'copyright*' -o -iname 'thirdpartynotices*' -o -iname 'authors*' \) -not -path '*/.git/*' -print0)
done



install -Dm755 \
  "$root/.build/whisper-private/liblingua-whisper.so" \
  "$stage/$name/libacross-whisper.so"

strip --strip-unneeded "$stage/$name/libacross-whisper.so"

install -Dm644 \
  "$root/.build/whisper.cpp/LICENSE" \
  "$stage/$name/licenses/whisper/LICENSE"

# Recognition model notices, distinct from engine source licences.
for document in OPENAI-LICENSE OPENAI-README.md GGML-MODEL-CARD.md revision.txt original-revision.txt; do
    install -Dm644 "$root/licensing/evidence/whisper/$document" "$stage/$name/licenses/whisper-models/$document"
done
for document in LICENSE README.md source-revision.txt sha256.txt; do
    install -Dm644 "$root/licensing/evidence/tesseract/$document" "$stage/$name/licenses/tesseract-models/$document"
done
# Keep the legacy checksum file consistent with the reviewed model identities.
cmp "$root/.build/ocr-checksums/sha256.txt" "$root/licensing/evidence/tesseract/sha256.txt"
install -m644 "$root/.build/ocr-checksums/sha256.txt" "$stage/$name/ocr-sha256.txt"
# Raster launcher assets are generated from the checked-in design before packaging.
for size in 86 108 128 172; do
  test -s "$stage/$name/icons/$size.png"
done
src="$root/.build/bergamot"
while IFS= read -r -d '' f; do
  rel="${f#"$src"/}"
  install -Dm644 "$f" "$stage/$name/licenses/$rel"
done < <(find "$src" -type f \( -iname 'license*' -o -iname 'copying*' -o -iname 'notice*' -o -iname 'licence*' -o -iname 'copyright*' -o -iname 'authors*' -o -iname 'patents*' -o -iname 'legal*' \) -not -path '*/.git/*' -print0)
# Strip staged copies only and fail if any forbidden system dependency remains.
for binary in "$stage/$name/harbour-across" "$stage/$name/"*.so; do
  strip --strip-unneeded "$binary"
  if readelf -d "$binary" | grep -E 'NEEDED.*(libarchive\.so|libpcre2-8\.so|libzstd\.so|libbz2\.so)'; then
    echo "Unapproved shared dependency remains: $binary" >&2
    exit 1
  fi
done
# Omit only empty notice placeholders; retain all nonempty upstream texts.
find "$stage/$name/licenses" -type f -empty -print -delete
# Keep distinct eSpeak revisions intact; link only byte-identical staged files.
python3 "$root/scripts/deduplicate-espeak-data.py" "$stage/$name"
tar -czf "$top/SOURCES/$name.tar.gz" -C "$stage" "$name"
rpmbuild -bb --target aarch64 --define "_topdir $top" rpm/harbour-across-ui.spec
find "$top/RPMS" -name '*.rpm'
