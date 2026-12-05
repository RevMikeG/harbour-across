#!/usr/bin/env bash
set -euo pipefail
repo=RevMikeG/lingua-models
tag=m2m100-418m-int8-v1
archive="$(realpath "$1")"
test "$(basename "$archive")" = m2m100-418m-int8.tar.gz
test -s "$archive"
gh auth status
# Use the model manifest's exact upstream revision for the original licence.
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
tar -xOf "$archive" m2m100-418m-int8/lingua-experimental.json > "$tmp/manifest.json"
rev="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["revision"])' "$tmp/manifest.json")"
[[ "$rev" =~ ^[0-9a-f]{40}$ ]]
# The Hugging Face model declares MIT in its model card, but has no LICENSE file.
curl -fL "https://huggingface.co/facebook/m2m100_418M/resolve/$rev/README.md" -o "$tmp/UPSTREAM-MODEL-CARD.md"
grep -Eiq '^license:[[:space:]]*mit[[:space:]]*
# Stop rather than redistribute without the upstream licence.
grep -qi 'MIT License' "$tmp/LICENSE-M2M100"
if ! gh repo view "$repo" >/dev/null 2>&1; then
  gh repo create "$repo" --public --description "Versioned offline translation model packs for Lingua on Sailfish OS" --add-readme
fi
test "$(gh repo view "$repo" --json visibility --jq .visibility)" = PUBLIC
(cd "$(dirname "$archive")"; sha256sum "$(basename "$archive")") > "$tmp/m2m100-418m-int8.tar.gz.sha256"
cat > "$tmp/notes.md" <<EOF
M2M-100 418M, converted to CTranslate2 4.6.0 INT8 for Lingua.

Upstream: https://huggingface.co/facebook/m2m100_418M/tree/$rev
Conversion: https://github.com/RevMikeG/harbour-lingua/blob/main/scripts/prepare-m2m100.py
The upstream model card declares MIT; the original Fairseq MIT notice and conversion manifest are attached.
100 languages; quality varies by direction. Experimental native Sailfish pack.
EOF
gh release create "$tag" --repo "$repo" --title "M2M-100 418M INT8 v1" --notes-file "$tmp/notes.md" --draft "$archive" "$tmp/m2m100-418m-int8.tar.gz.sha256" "$tmp/LICENSE-M2M100" "$tmp/UPSTREAM-MODEL-CARD.md" "$tmp/manifest.json"
gh release view "$tag" --repo "$repo"
echo "Review the draft and licence, then publish with:"
echo "gh release edit $tag --repo $repo --draft=false"
 "$tmp/UPSTREAM-MODEL-CARD.md"
curl -fL "https://raw.githubusercontent.com/facebookresearch/fairseq/main/LICENSE" -o "$tmp/LICENSE-M2M100"
# Stop rather than redistribute without the upstream licence.
grep -qi 'MIT License' "$tmp/LICENSE-M2M100"
if ! gh repo view "$repo" >/dev/null 2>&1; then
  gh repo create "$repo" --public --description "Versioned offline translation model packs for Lingua on Sailfish OS" --add-readme
fi
test "$(gh repo view "$repo" --json visibility --jq .visibility)" = PUBLIC
(cd "$(dirname "$archive")"; sha256sum "$(basename "$archive")") > "$tmp/m2m100-418m-int8.tar.gz.sha256"
cat > "$tmp/notes.md" <<EOF
M2M-100 418M, converted to CTranslate2 4.6.0 INT8 for Lingua.

Upstream: https://huggingface.co/facebook/m2m100_418M/tree/$rev
Conversion: https://github.com/RevMikeG/harbour-lingua/blob/main/scripts/prepare-m2m100.py
Original model licence and conversion manifest are attached.
100 languages; quality varies by direction. Experimental native Sailfish pack.
EOF
gh release create "$tag" --repo "$repo" --title "M2M-100 418M INT8 v1" --notes-file "$tmp/notes.md" --draft "$archive" "$tmp/m2m100-418m-int8.tar.gz.sha256" "$tmp/LICENSE-M2M100" "$tmp/manifest.json"
gh release view "$tag" --repo "$repo"
echo "Review the draft and licence, then publish with:"
echo "gh release edit $tag --repo $repo --draft=false"
