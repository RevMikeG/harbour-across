#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
sherpa="$(realpath ../harbour-lingua-repro)"
echo "=== APPLICATION ==="
git status --short
git log -1 --oneline
echo "=== APPROVED MODEL CATALOGUE ==="
python3 scripts/validate-release-catalogue.py
python3 scripts/generate-voice-allowlist.py --check
python3 scripts/generate-voice-identities.py --check
echo "=== RPM ==="
rpmfile="$(find .build/rpmbuild-ui/RPMS/aarch64 -name 'harbour-across*.rpm' -printf '%T@ %p\n' | sort -nr | head -1 | cut -d' ' -f2-)"
test -f "$rpmfile"
sha256sum "$rpmfile"
rpm -qp --qf '%{NAME} %{VERSION}-%{RELEASE} %{ARCH}\n%{LICENSE}\n' "$rpmfile"
rpm -qpR "$rpmfile"
echo "=== PRIVATE LIBRARIES ==="
for f in .build/piper-aarch64-local/lib{piper,across-piper,across-espeak}.so "$sherpa/.build/sherpa-aarch64/liblingua-tts.so"; do
    test -s "$f"
    sha256sum "$f"
    readelf -d "$f" | grep NEEDED || true
done
echo "=== PIPER SOURCE AND STATIC DEPENDENCIES ==="
find .build/voice-audit/upstream .build/piper-aarch64-local -name .git -o -name '*.a' -o -name CMakeCache.txt -o -name COPYING -o -name LICENSE | sort
echo "=== SHERPA DEPENDENCY SOURCES ==="
for dir in "$sherpa"/.build/sherpa-aarch64/_deps/*-src; do
    [[ -d "$dir" ]] || continue
    echo "$(basename "$dir"): $(du -sh "$dir" | cut -f1)"
done
echo "=== EXISTING SOURCE ARCHIVES ==="
ls -lh .build/release/*.tar.gz 2>/dev/null || true
echo "=== SDK AND VALIDATOR ==="
command -v sfdk || true
command -v harbour-validator || true
sfdk --version || true
echo "=== REMAINING SOURCE STATUS ==="
grep -A 12 'Outstanding requirements' scripts/prepare-release-source.sh || true
echo "PASS: Inventory collected (not a public release clearance)"
