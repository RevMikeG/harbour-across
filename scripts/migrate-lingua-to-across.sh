#!/bin/sh
# Run as the phone's normal user, outside Sailjail, with both apps closed.
# Dry-run by default. Verify each source directory belongs to Mike Green's Lingua.
set -eu
case "${1:-}" in ""|--apply) ;; *) echo "Usage: $0 [--apply]" >&2; exit 2;; esac
apply="${1:-}"
data="${XDG_DATA_HOME:-$HOME/.local/share}"
conf="${XDG_CONFIG_HOME:-$HOME/.config}"
copy_dir() {
  [ -d "$1" ] || return 0
  [ ! -L "$1" ] || { echo "Skipping symlink $1"; return 0; }
  printf '%s -> %s\n' "$1" "$2"
  if [ "$apply" = --apply ]; then
    mkdir -p "$2"
    cp -an "$1/." "$2/"
  fi
}
copy_file() {
  [ -f "$1" ] || return 0
  [ ! -L "$1" ] || { echo "Skipping symlink $1"; return 0; }
  printf '%s -> %s\n' "$1" "$2"
  if [ "$apply" = --apply ]; then
    mkdir -p "$(dirname "$2")"
    cp -an "$1" "$2"
  fi
}
for part in models tessdata tts-voices speech-models; do
  copy_dir "$data/uk.thegreens/Lingua/$part" "$data/uk.thegreens/Across/$part"
  copy_dir "$data/harbour-lingua/$part" "$data/harbour-across/$part"
  copy_dir "$data/harbour-lingua/harbour-lingua/$part" "$data/harbour-across/harbour-across/$part"
done
copy_file "$data/uk.thegreens/Lingua/translation-history.json" "$data/uk.thegreens/Across/translation-history.json"
copy_file "$data/harbour-lingua/translation-history.json" "$data/harbour-across/translation-history.json"
copy_file "$data/harbour-lingua/harbour-lingua/translation-history.json" "$data/harbour-across/harbour-across/translation-history.json"
copy_file "$conf/uk.thegreens/Lingua.conf" "$conf/uk.thegreens/Across.conf"
copy_file "$conf/harbour-lingua.conf" "$conf/harbour-across.conf"
copy_file "$conf/harbour-lingua/harbour-lingua.conf" "$conf/harbour-across/harbour-across.conf"
[ "$apply" = --apply ] || echo "Dry run only. Review paths before using --apply."
echo "Old data is not deleted. Existing destination files are not overwritten."
