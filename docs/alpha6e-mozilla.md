# Mozilla Remote Settings experiment

The native GUI remains Alpha6d. The host-only preparation tool uses Mozilla's
official translations-models-v2 collection. It groups only complete, identical
release version and architecture sets, rejects ambiguous duplicates, verifies
both compressed and decompressed SHA-256 and byte lengths, and never pivots.
The first experiment excludes base-memory and prerelease models.

On Debian install the zstd command if absent. Then:
    
    python3 scripts/prepare-mozilla-pack.py --list

Choose an exact listed direction, version and architecture. Review the
original model metadata for precision and licence before passing --precision.
See --help for the remaining arguments. The output is a local experimental
archive, not a public catalogue entry. Native ARM testing is required.
The pinned Bergamot build predates some current Firefox model features;
a complete set of checksums is not evidence of inference compatibility.

References:
- https://bugzilla.mozilla.org/show_bug.cgi?id=1982594
- https://github.com/mozilla/firefox-translations-models
- https://firefox-source-docs.mozilla.org/services/settings/index.html
