# Speech build provenance — Alpha 7

Device-tested source revisions:
- whisper.cpp: 4979e04f5dcaccb36057e059bbaed8a2f5288315 (v1.8.2)
- sherpa-onnx: 11afbd009a7f8c08f4bcf2fc1b265d0df4670fbf (v1.13.8)

SDK: SailfishOS-5.1.0.11-aarch64. Build jobs: 2.

Sherpa fetched dependencies: asio, cargs, eigen, espeak_ng, hclust_cpp, json, kaldi_decoder, kaldifst, kaldi_native_fbank, kissfft, onnxruntime, openfst, piper_phonemize, portaudio, simple-sentencepiece, websocketpp. Fetched does not necessarily mean linked.

Pinned Sherpa recipes identify eSpeak NG ed530aa113046142eb5115cf2fc9157854d0ffe1, Piper phonemize f3ff95afc03640bc1399e113e83361192a2fafb4, and the prebuilt ONNX Runtime 1.28.2 AArch64 static archive (SHA256 fba13fa68dbc9305512869bfa74f53a15e7af983c44ba8a9cbecbce5c21b33b3).

Local modifications: Whisper git-vars.cmake; Sherpa CMakeLists.txt and cmake/show-info.cmake; Eigen CMakeLists.txt Git invocation; KissFFT source compile flags to remove libmvec dependency. Capture exact changes using scripts/capture-speech-build.sh on the original build host.

The inventory is evidence, not a complete reproducible build. ONNX Runtime's exact source/build recipe and transitive dependencies remain a release gate. Do not publish a binary until the combined-work licensing and corresponding source review is complete. No licence change is authorised by this document.
