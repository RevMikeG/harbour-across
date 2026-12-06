# Candidate clean speech build

Test in a separate clone; do not overwrite the device-tested Alpha 7 libraries.
On the host run bash scripts/prepare-speech-sources.sh; then in the AArch64 SDK run bash scripts/build-whisper-private.sh and bash scripts/build-sherpa-private.sh.

The patches reproduce the supplied working source modifications. The Sherpa recipe uses the captured cache options, including enabled features that may not be linked into the TTS target. This is an experimental clean build, not yet proven reproducible. SDK network access, FetchContent tools and patch availability must be verified. ONNX Runtime's prebuilt archive provenance remains unresolved. A clean build is not a licence clearance.

Reference SHA256 (unstripped original Alpha 7 libraries):
- liblingua-whisper.so: f988eb783887dd209f9a14e8d3006c090700292911d2b620c5b963e83e9a7fa1
- liblingua-tts.so: 1fd47235d1e5129996f933332beb5f96d78aa1f6b51f880093201d9836284bed

Differences in binary hashes may reflect paths or build metadata; compare dependencies, ABI and functional tests as well. No public distribution until release gates are cleared.
