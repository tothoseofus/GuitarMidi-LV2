cmake_minimum_required(VERSION 3.10)
# set -DCMAKE_POLICY_VERSION_MINIMUM=3.5
# set policy version to 3.5 to allow for use of cmake_policy in the debian.cmake file, which is used to set policies that are required for compatibility with older cmake versions used in debian stable

project("GuitarMidi-Core")

option(WITH_TRACING_INFO "Build with tracing logs" OFF)
option(WITH_AUDIO_OUTPUT "Build with audio output support" OFF)
set(RING_BUFFER_SIZE "8" CACHE STRING "Number of frames to store in the ring buffer") 
set(NUM_INFERENCE_THREADS "4" CACHE STRING "Number of threads to use for inference")

message("Ring buffer size: ${RING_BUFFER_SIZE}")
message("Number of inference threads: ${NUM_INFERENCE_THREADS}")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
configure_file(include/guitarmidi/config.hpp.in include/guitarmidi/config.hpp)
include_directories(${CMAKE_CURRENT_BINARY_DIR}/include)


include_directories(include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Bundle the same Zita-resampler 1.11.2 sources as upstream GuitarMidi.
# Keep a separate static target so the standalone regression can use it
# without linking TensorFlow Lite.
set(ZITA_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../ext/zita-resampler-1.11.2/source")
set(ZITA_SRCS
    ${ZITA_SRC_DIR}/cresampler.cc
    ${ZITA_SRC_DIR}/resampler-table.cc
    ${ZITA_SRC_DIR}/resampler.cc
    ${ZITA_SRC_DIR}/vresampler.cc)
find_package(Threads REQUIRED)
add_library(guitarmidi_zita_resampler STATIC ${ZITA_SRCS})
set_target_properties(guitarmidi_zita_resampler PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(guitarmidi_zita_resampler PUBLIC "${ZITA_SRC_DIR}")
target_link_libraries(guitarmidi_zita_resampler PUBLIC Threads::Threads)
if(MSVC)
    target_compile_definitions(guitarmidi_zita_resampler PRIVATE _USE_MATH_DEFINES)
endif()

# Keep the scalar arithmetic order of the upstream SIMD kernel. In particular,
# AArch64 compilers must not fuse the separate mul/add operations.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
    set_source_files_properties(src/filterbank.cpp tests/filterbank_window_regression.cpp
        PROPERTIES COMPILE_OPTIONS "-ffp-contract=off")
endif()
set(FILTERBANK_DSP_SOURCES
    src/filterbank.cpp src/fretboardrepresentation.cpp src/guitarnote.cpp src/guitarstring.cpp)
option(BUILD_TOOLS "Build standalone filterbank benchmark" OFF)
if(BUILD_TOOLS OR (BUILD_TESTING AND NOT CMAKE_CROSSCOMPILING))
    add_executable(filterbank_bench ../tools/filterbank_bench.cpp ${FILTERBANK_DSP_SOURCES})
endif()

if(BUILD_TESTING AND NOT CMAKE_CROSSCOMPILING)
    add_executable(resampling_regression tests/resampling_regression.cpp)
    target_include_directories(resampling_regression PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_link_libraries(resampling_regression PRIVATE guitarmidi_zita_resampler)
    add_test(NAME resampling_regression COMMAND resampling_regression)
    add_executable(filterbank_window_regression tests/filterbank_window_regression.cpp ${FILTERBANK_DSP_SOURCES})
    target_include_directories(filterbank_window_regression PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    add_test(NAME filterbank_window_regression COMMAND filterbank_window_regression)
    # Exercise optional audio-output code in CI even for headless LV2 builds.
    add_executable(filterbank_window_regression_audio_output
        tests/filterbank_window_regression.cpp ${FILTERBANK_DSP_SOURCES})
    target_compile_definitions(filterbank_window_regression_audio_output PRIVATE WITH_AUDIO_OUTPUT)
    add_test(NAME filterbank_window_regression_audio_output
        COMMAND filterbank_window_regression_audio_output)
    option(GUITARMIDI_WINDOW_TEST_ASAN "Enable AddressSanitizer for filterbank regression" OFF)
    if(GUITARMIDI_WINDOW_TEST_ASAN AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
        foreach(test_target filterbank_window_regression filterbank_window_regression_audio_output)
            target_compile_options(${test_target} PRIVATE -fsanitize=address -fno-omit-frame-pointer)
            set_property(TARGET ${test_target} APPEND_STRING PROPERTY LINK_FLAGS " -fsanitize=address")
        endforeach()
    endif()
endif()

#find_package(OpenMP REQUIRED)
# pkg_check_modules(Pango REQUIRED pango)

# add_subdirectory(tflite_custom_op_example)

# Read TF_VERSION file to get TensorFlow version
file(READ "${TENSORFLOW_SOURCE_DIR}/tensorflow/tf_version.bzl" TF_VERSION_BZL)
#message ("TF_VERSION_BZL contents: ${TF_VERSION_BZL}")
string(REGEX MATCH "TF_VERSION\\s* = \\s*\"([0-9]+)\\.([0-9]+)\\.([0-9]+)\"" _ "${TF_VERSION_BZL}")

if(NOT CMAKE_MATCH_1)
  message(FATAL_ERROR "Could not determine Tensorflow version from tf_version.bzl contents: ${TF_VERSION_BZL}")
endif()

set(TF_MAJOR ${CMAKE_MATCH_1})
set(TF_MINOR ${CMAKE_MATCH_2})
set(TF_PATCH ${CMAKE_MATCH_3})
set(TF_VERSION_SUFFIX "")

message("Building with Tensorflow version: ${TF_MAJOR}.${TF_MINOR}.${TF_PATCH}${TF_VERSION_SUFFIX}")


# Provide compile-time definitions in the recommended CMake form (no leading -D).
# This makes macros available globally; for target-specific definitions prefer
# `target_compile_definitions(<target> PRIVATE ...)` below.
## compile-time definitions will be added to the `guitarmidi` target below


option(LINK_TFLITE_FLEX "Enable tensorflowlite_flex library linkage" OFF)

set(TENSORFLOW_SOURCE_DIR "${CMAKE_SOURCE_DIR}/ext/tensorflow" CACHE PATH
  "Directory that contains the TensorFlow project"
)

message("TensorFlow source dir: ${TENSORFLOW_SOURCE_DIR}")
set(TFLITE_ENABLE_XNNPACK ON CACHE BOOL "Enable XNNPACK" FORCE)
set(CMAKE_DISABLE_IN_SOURCE_BUILD ON)
set(FETCHCONTENT_BASE_DIR "${CMAKE_BINARY_DIR}/_deps" CACHE PATH "" FORCE)

include_directories(${TENSORFLOW_SOURCE_DIR}  ${TENSORFLOW_SOURCE_DIR}/tensorflow/lite/delegates/xnnpack)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
add_subdirectory(
  "${TENSORFLOW_SOURCE_DIR}/tensorflow/lite"
  "${CMAKE_CURRENT_BINARY_DIR}/tensorflow-lite"
  EXCLUDE_FROM_ALL
)

set(SRC
    src/fretboard.cpp
    src/fretboardrepresentation.cpp
    src/guitarnote.cpp
    src/filterbank.cpp
    src/guitarstring.cpp
    src/noteinferencer.cpp
    src/modelinferencer.cpp
)

# The existing logging.cpp uses POSIX clock_gettime().
# It is not needed for normal operation when tracing is disabled.
if(NOT WIN32)
    list(APPEND SRC src/logging.cpp)
endif()

add_library(guitarmidi_core STATIC ${SRC})
if(GUITARMIDI_SYSEX_DIAGNOSTICS)
    target_compile_definitions(
        guitarmidi_core PRIVATE
        GUITARMIDI_SYSEX_DIAGNOSTICS
    )
endif()

if(GUITARMIDI_INFERENCE_DIAGNOSTICS)
    target_compile_definitions(
        guitarmidi_core PRIVATE
        GUITARMIDI_INFERENCE_DIAGNOSTICS
    )
endif()

set_target_properties(guitarmidi_core PROPERTIES POSITION_INDEPENDENT_CODE TRUE)



target_link_libraries(guitarmidi_core PUBLIC
    tensorflow-lite
    guitarmidi_zita_resampler
)

