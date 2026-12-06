#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
test "$(gcc -dumpmachine)" = aarch64-meego-linux-gnu
src="$root/.build/harbour-src"
build="$root/.build/harbour-build"
prefix="$root/.build/harbour-prefix"
common=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DBUILD_SHARED_LIBS=OFF -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_INSTALL_LIBDIR=lib)
cmake -S "$src/zlib" -B "$build/zlib" "${common[@]}" -DZLIB_BUILD_EXAMPLES=OFF
cmake --build "$build/zlib" --target zlibstatic --parallel 2
mkdir -p "$prefix/lib" "$prefix/include"
install -m644 "$build/zlib/libz.a" "$prefix/lib/libz.a"
install -m644 "$src/zlib/zlib.h" "$build/zlib/zconf.h" "$prefix/include/"
cmake -S "$src/zstd/build/cmake" -B "$build/zstd" "${common[@]}" -DZSTD_BUILD_SHARED=OFF -DZSTD_BUILD_STATIC=ON -DZSTD_BUILD_PROGRAMS=OFF -DZSTD_BUILD_TESTS=OFF -DZSTD_MULTITHREAD_SUPPORT=OFF
cmake --build "$build/zstd" --parallel 2
cmake --install "$build/zstd"
cmake -S "$src/pcre2" -B "$build/pcre2" "${common[@]}" -DPCRE2_BUILD_PCRE2_8=ON -DPCRE2_BUILD_PCRE2_16=OFF -DPCRE2_BUILD_PCRE2_32=OFF -DPCRE2_BUILD_TESTS=OFF -DPCRE2_BUILD_PCRE2GREP=OFF -DPCRE2_SUPPORT_JIT=OFF
cmake --build "$build/pcre2" --parallel 2
cmake --install "$build/pcre2"
# Private static Bzip2 for neural voice archives
mkdir -p "$build/bzip2"
for unit in blocksort huffman crctable randtable compress decompress bzlib; do
  gcc -O2 -fPIC \
    -I"$src/bzip2" \
    -c "$src/bzip2/$unit.c" \
    -o "$build/bzip2/$unit.o"
done

ar rcs "$prefix/lib/libbz2.a" "$build/bzip2/"*.o
install -m644 "$src/bzip2/bzlib.h" "$prefix/include/"

cmake -S "$src/libarchive" -B "$build/libarchive" "${common[@]}" -DCMAKE_PREFIX_PATH="$prefix" -DENABLE_ZLIB=ON -DZLIB_LIBRARY="$prefix/lib/libz.a" -DZLIB_INCLUDE_DIR="$prefix/include" -DENABLE_ZSTD=ON -DZSTD_LIBRARY="$prefix/lib/libzstd.a" -DZSTD_INCLUDE_DIR="$prefix/include" -DENABLE_BZip2=ON -DBZIP2_LIBRARIES="$prefix/lib/libbz2.a" -DBZIP2_LIBRARY_RELEASE="$prefix/lib/libbz2.a" -DBZIP2_INCLUDE_DIR="$prefix/include" -DENABLE_LZMA=OFF -DENABLE_LZ4=OFF -DENABLE_LZO=OFF -DENABLE_LIBB2=OFF -DENABLE_OPENSSL=OFF -DENABLE_MBEDTLS=OFF -DENABLE_NETTLE=OFF -DENABLE_LIBXML2=OFF -DENABLE_EXPAT=OFF -DENABLE_PCREPOSIX=OFF -DENABLE_PCRE2POSIX=OFF -DENABLE_ACL=OFF -DENABLE_XATTR=OFF -DENABLE_ICONV=OFF -DENABLE_TEST=OFF -DENABLE_TAR=OFF -DENABLE_CPIO=OFF -DENABLE_CAT=OFF -DENABLE_UNZIP=OFF
cmake --build "$build/libarchive" --target archive_static --parallel 2
install -m644 "$build/libarchive/libarchive/libarchive.a" "$prefix/lib/"
install -m644 "$src/libarchive/libarchive/archive.h" "$src/libarchive/libarchive/archive_entry.h" "$prefix/include/"
for lib in archive z zstd pcre2-8 bz2; do test -s "$prefix/lib/lib$lib.a"; done
echo "Private static dependencies ready"
