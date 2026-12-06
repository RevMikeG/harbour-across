# Captured Alpha 7 SDK configuration

The original build host successfully ran scripts/capture-speech-build.sh. The following values were reported from its CMake cache, not inferred from earlier experimental commands.

## Whisper

Release, static dependencies, CPU armv8-a, native tuning disabled, no OpenMP, BLAS, CUDA, Metal, OpenCL, Vulkan or other accelerator backends. No tests, examples or server.

## Sherpa

CMAKE_BUILD_TYPE is empty in the captured cache. BUILD_SHARED_LIBS=OFF.
Enabled: C API, TTS, binary, C API examples, PortAudio, speaker diarization, WebSocket, static libstdc++ linking, preference for preinstalled ONNX Runtime.
Disabled: tests, checks, Python, JNI, GPU, sanitizer, WASM, vendor accelerator options.
These cached settings do not prove that every enabled target was compiled or linked into lingua-tts; use the target link command and compile flags for that determination.

## Exact downstream patches

patches/speech/eigen.patch and kissfft.patch are transcribed from the successful host inventory. The main Whisper and Sherpa Git patches were captured on the host but their full contents have not yet been supplied for review.

## ONNX Runtime

The supplied depth-two listing of the fetched static runtime shows headers and lib/libonnxruntime.a but no notices. Do not infer that upstream notice requirements are satisfied. Obtain and verify the exact archive's provenance, source revision, build configuration and third-party notices before publication.

No clean rebuild has yet been demonstrated.
