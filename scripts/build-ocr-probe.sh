#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu
prefix="$root/.build/ocr-prefix"
common=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DBUILD_SHARED_LIBS=OFF -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_INSTALL_PREFIX="$prefix")
cmake -S .build/ocr-leptonica -B .build/ocr-lept-build "${common[@]}" -DBUILD_PROG=OFF -DSW_BUILD=OFF -DENABLE_PNG=OFF -DENABLE_JPEG=OFF -DENABLE_TIFF=OFF -DENABLE_GIF=OFF -DENABLE_WEBP=OFF -DENABLE_OPENJPEG=OFF -DENABLE_ZLIB=OFF
cmake --build .build/ocr-lept-build --parallel 2
cmake --install .build/ocr-lept-build
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig:${PKG_CONFIG_PATH:-}"
cmake -S .build/ocr-tesseract -B .build/ocr-tess-build "${common[@]}" -DCMAKE_PREFIX_PATH="$prefix" -DSW_BUILD=OFF -DBUILD_TRAINING_TOOLS=OFF -DBUILD_TESTS=OFF -DGRAPHICS_DISABLED=ON -DDISABLED_LEGACY_ENGINE=ON -DOPENMP_BUILD=OFF -DCMAKE_DISABLE_FIND_PACKAGE_CURL=ON -DCMAKE_DISABLE_FIND_PACKAGE_LibArchive=ON
cmake --build .build/ocr-tess-build --parallel 2 --target libtesseract
cmake --install .build/ocr-tess-build --component Development || true
mkdir -p .build/ocr-aarch64
tess="$(find .build/ocr-tess-build -name libtesseract.a -print -quit)"
lept="$(find "$prefix/lib" -name libleptonica.a -o -name liblept.a | head -1)"
test -s "$tess"
test -s "$lept"
g++ -std=c++17 -O2 -fPIC -shared -fvisibility=hidden -I.build/ocr-tesseract/include -I.build/ocr-tess-build/include -I"$prefix/include" experiments/ocr/engine.cpp "$tess" "$lept" "$root/.build/harbour-prefix/lib/libarchive.a" "$root/.build/harbour-prefix/lib/libzstd.a" "$root/.build/harbour-prefix/lib/libz.a" -pthread -Wl,--exclude-libs,ALL -Wl,-Bsymbolic-functions -Wl,--no-undefined -o .build/ocr-aarch64/liblingua-ocr.so
readelf -h .build/ocr-aarch64/liblingua-ocr.so | grep Machine
readelf -d .build/ocr-aarch64/liblingua-ocr.so | grep NEEDED
nm -D --defined-only .build/ocr-aarch64/liblingua-ocr.so | grep lingua_ocr

g++ -std=c++17 -O2 experiments/ocr/probe.cpp -ldl -o .build/ocr-aarch64/lingua-ocr-probe
