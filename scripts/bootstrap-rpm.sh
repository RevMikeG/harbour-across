#!/usr/bin/env bash
# SPDX-License-Identifier: MPL-2.0
# Experimental clean rebuild from a matching extracted release source archive.
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
export ACROSS_SHERPA_ROOT="$root"
for tool in sfdk python3 cmake ninja git; do command -v "$tool" >/dev/null; done
test -d upstream || { echo "Extract the matching full release source archive first." >&2; exit 1; }
mkdir -p .build
restore() {
    test -d "$1" || { echo "Missing source: $1" >&2; exit 1; }
    if [[ ! -e "$2" ]]; then mkdir -p "$(dirname "$2")"; cp -a "$1" "$2"; fi
}
for dep in bergamot ctranslate2 ct2-sentencepiece ocr-leptonica ocr-tesseract harbour-src whisper.cpp sherpa-onnx; do
    restore "upstream/$dep" ".build/$dep"
done
restore upstream/piper .build/piper-aarch64-source
restore upstream/piper-espeak-ng .build/piper-aarch64-deps/espeak-ng
restore upstream/piper-openjtalk .build/piper-aarch64-deps/openjtalk
mkdir -p .build/sherpa-aarch64/_deps
for dep in upstream/sherpa-deps/*-src; do
    restore "$dep" ".build/sherpa-aarch64/_deps/$(basename "$dep")"
done
sfdk config target=SailfishOS-5.1.0.11-aarch64
sfdk build-init
sfdk build-shell --maintain zypper install -y 'pkgconfig(qt5embedwidget)'
python3 scripts/render-icons.py
bash scripts/prepare-ocr-checksums.sh
python3 scripts/check-pulley-menus.py
python3 scripts/validate-release-catalogue.py
sfdk build-shell bash scripts/build-sailfish.sh -DCMAKE_POSITION_INDEPENDENT_CODE=ON
sfdk build-shell bash scripts/build-whisper-private.sh
if [[ ! -s .build/sherpa-aarch64/liblingua-tts.so ]]; then
    sfdk build-shell bash scripts/build-sherpa-private.sh
fi
if [[ ! -s .build/piper-aarch64-local/libpiper.so ]]; then
    if [[ ! -s .build/piper-reconstruction/build/libpiper.so ]]; then
        sfdk build-shell bash scripts/build-piper-native.sh
    fi
    test ! -e .build/piper-aarch64-local
    # Preserve the reconstruction build tree; symlink rather than moving CMake outputs.
    ln -s piper-reconstruction/build .build/piper-aarch64-local
fi
if [[ ! -s .build/piper-aarch64-local/libacross-piper.so ]]; then
    sfdk build-shell env ACROSS_PIPER_ADAPTER_OUTPUT="$root/.build/piper-aarch64-local" bash scripts/build-piper-adapter.sh
fi
# The independent shared phonemization data build is not automated yet.
# Do not substitute Piper's different data revision or change expected hashes.
test -d .build/espeak-data-audit/build-native/espeak-ng-data || {
    echo "Missing independently generated shared eSpeak data. See README clean-build limitations." >&2
    exit 1
}
sfdk build-shell env -u ACROSS_DEVELOPMENT_BUILD ACROSS_INTERNAL_PRODUCTION_TEST=1 ACROSS_LOCAL_REBUILD=1 ACROSS_SHERPA_ROOT="$root" bash scripts/package-ui.sh
version="$(awk '/^Version:/ {print $2}' rpm/harbour-across-ui.spec)"
release="$(awk '/^Release:/ {print $2}' rpm/harbour-across-ui.spec)"
rpm=".build/rpmbuild-ui/RPMS/aarch64/harbour-across-${version}-${release}.aarch64.rpm"
test -s "$rpm"
sfdk check -s harbour "$rpm"
sfdk check -s rpmlint "$rpm"
sha256sum "$rpm"
