#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
test "$(git branch --show-current)" = release/0.3.0-beta1
python3 scripts/validate-release-catalogue.py
python3 scripts/generate-voice-identities.py --check
python3 - <<'PY'
import json
from pathlib import Path
assert [v["id"] for v in json.loads(Path("assets/tts-voices.json").read_text())["voices"]] == ["piper-de_DE-thorsten_cc0-medium"]
PY
git diff --quiet
git diff --cached --quiet
sfdk config target=SailfishOS-5.1.0.11-aarch64
sfdk build-shell bash -c '
unset ACROSS_DEVELOPMENT_BUILD
export ACROSS_INTERNAL_PRODUCTION_TEST=1
export ACROSS_SHERPA_ROOT="$(realpath ../harbour-lingua-repro)"
bash scripts/package-ui.sh
'
rpm=".build/rpmbuild-ui/RPMS/aarch64/harbour-across-0.3.0-17.beta1.aarch64.rpm"
test -s "$rpm"
sfdk check -s harbour "$rpm"
# Keep rpmlint output for review even if it returns nonzero.
sfdk check -s rpmlint "$rpm" > /tmp/across-beta1-rpmlint.log 2>&1 || echo "Review /tmp/across-beta1-rpmlint.log"
ACROSS_SHERPA_ROOT="$(realpath ../harbour-lingua-repro)" bash scripts/prepare-release-source.sh
source=".build/release/harbour-across-0.3.0-17.beta1-source-INCOMPLETE.tar.gz"
sha256sum -c "$source.sha256"
sha256sum "$rpm" "$source"
echo "Candidate prepared; NOT cleared for public distribution"
