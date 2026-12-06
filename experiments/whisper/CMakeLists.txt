cmake_minimum_required(VERSION 3.14)

project(lingua_whisper LANGUAGES C CXX)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_STANDARD 17)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(GGML_NATIVE OFF CACHE BOOL "" FORCE)
set(GGML_OPENMP OFF CACHE BOOL "" FORCE)
set(GGML_BLAS OFF CACHE BOOL "" FORCE)
set(GGML_CCACHE OFF CACHE BOOL "" FORCE)
set(GGML_CPU_ARM_ARCH armv8-a CACHE STRING "" FORCE)

set(WHISPER_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_SERVER OFF CACHE BOOL "" FORCE)

add_subdirectory(
    "${CMAKE_CURRENT_SOURCE_DIR}/../../.build/whisper.cpp"
    whisper
    EXCLUDE_FROM_ALL
)

add_library(lingua-whisper SHARED engine.cpp)

target_link_libraries(lingua-whisper PRIVATE whisper)

target_compile_options(lingua-whisper PRIVATE
    -fvisibility=hidden
    -fvisibility-inlines-hidden
)

target_link_options(lingua-whisper PRIVATE
    "-Wl,--exclude-libs,ALL"
    "-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/engine.exports"
)

set_target_properties(lingua-whisper PROPERTIES
    OUTPUT_NAME lingua-whisper
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
