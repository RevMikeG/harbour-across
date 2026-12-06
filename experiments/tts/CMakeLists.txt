add_library(lingua-tts SHARED engine.cpp)

target_include_directories(
    lingua-tts PRIVATE
    "${CMAKE_SOURCE_DIR}"
)

target_link_libraries(
    lingua-tts PRIVATE
    sherpa-onnx-c-api
)

target_compile_options(
    lingua-tts PRIVATE
    -fvisibility=hidden
    -fvisibility-inlines-hidden
)

target_link_options(
    lingua-tts PRIVATE
    "-Wl,--exclude-libs,ALL"
    "-Wl,--no-undefined"
    "-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/engine.exports"
)

set_target_properties(
    lingua-tts PROPERTIES
    OUTPUT_NAME lingua-tts
    POSITION_INDEPENDENT_CODE ON
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
