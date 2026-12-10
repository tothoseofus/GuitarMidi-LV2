# Install the licence texts for the project, historical model and dependencies.
# Keep third-party notices in separate directories; do not relabel them as GPL.
set(_gm_bundle "guitarmidi-pistomp.lv2")
install(FILES "${CMAKE_SOURCE_DIR}/LICENSE"
    DESTINATION "${_gm_bundle}" RENAME LICENSE.txt)
install(FILES "${CMAKE_SOURCE_DIR}/python/LICENSE"
    DESTINATION "${_gm_bundle}" RENAME MODEL-LICENSE.txt)
install(FILES "${CMAKE_SOURCE_DIR}/LICENSING.md"
              "${CMAKE_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
    DESTINATION "${_gm_bundle}")

# Required principal notices: use the actual pinned dependency sources.
# XNNPACK's TensorFlow CMake module sets SOURCE_DIR to CMAKE_BINARY_DIR/xnnpack.
install(FILES "${TENSORFLOW_SOURCE_DIR}/LICENSE"
    DESTINATION "${_gm_bundle}/licenses/tensorflow")
install(FILES "${CMAKE_BINARY_DIR}/xnnpack/LICENSE"
    DESTINATION "${_gm_bundle}/licenses/xnnpack")

# Retain the original filenames and directory structure of discovered notices.
# Restrict the search to dependency source roots (not the entire build tree).
function(guitarmidi_install_dependency_notices source destination)
    if(NOT IS_DIRECTORY "${source}")
        return()
    endif()
    file(GLOB_RECURSE _notices LIST_DIRECTORIES false RELATIVE "${source}"
        "${source}/LICENSE*" "${source}/LICENCE*" "${source}/COPYING*"
        "${source}/NOTICE*" "${source}/COPYRIGHT*"
        "${source}/[Ll]icense*" "${source}/[Cc]opyright*"
        "${source}/*.license" "${source}/readme2d.txt"
        "${source}/Flac Licence.txt" "${source}/Ogg Vorbis Licence.txt")
    # Some components (e.g. KleidiAI) keep SPDX texts under LICENSES/.
    file(GLOB _spdx_texts LIST_DIRECTORIES false RELATIVE "${source}"
        "${source}/LICENSES/*")
    list(APPEND _notices ${_spdx_texts})
    list(REMOVE_DUPLICATES _notices)
    foreach(_notice IN LISTS _notices)
        if(_notice MATCHES "(^|/)\\.git(/|$)")
            continue()
        endif()
        get_filename_component(_dir "${_notice}" DIRECTORY)
        install(FILES "${source}/${_notice}"
            DESTINATION "${_gm_bundle}/licenses/${destination}/${_dir}")
    endforeach()
endfunction()

# TensorFlow is a large submodule; include its top-level additional notices
# without copying unrelated platform and test dependency notice trees.
file(GLOB _tf_notices LIST_DIRECTORIES false
    "${TENSORFLOW_SOURCE_DIR}/NOTICE*" "${TENSORFLOW_SOURCE_DIR}/COPYING*"
    "${TENSORFLOW_SOURCE_DIR}/LICENSE.*")
if(_tf_notices)
    install(FILES ${_tf_notices} DESTINATION "${_gm_bundle}/licenses/tensorflow")
endif()

foreach(_dependency IN ITEMS xnnpack abseil-cpp eigen ruy gemmlowp cpuinfo
        flatbuffers farmhash fft2d ml_dtypes neon2sse fp16_headers
        FP16-source pthreadpool-source pthreadpool fxdiv kleidiai)
    guitarmidi_install_dependency_notices(
        "${CMAKE_BINARY_DIR}/${_dependency}" "${_dependency}")
endforeach()

# Also retain the notices in tracked vendored dependencies, independently of
# the versions fetched by TensorFlow. Do not recurse into the TF submodule.
file(GLOB _vendored LIST_DIRECTORIES true "${CMAKE_SOURCE_DIR}/ext/*")
foreach(_source IN LISTS _vendored)
    get_filename_component(_name "${_source}" NAME)
    if(IS_DIRECTORY "${_source}" AND NOT _name STREQUAL "tensorflow")
        guitarmidi_install_dependency_notices("${_source}" "vendored/${_name}")
    endif()
endforeach()
# Zita is statically linked; preserve its original copyright and licence.
install(FILES "${CMAKE_SOURCE_DIR}/ext/zita-resampler-1.11.2/COPYING"
    DESTINATION "${_gm_bundle}" RENAME ZITA-RESAMPLER-LICENSE.txt)
install(FILES "${CMAKE_SOURCE_DIR}/ext/zita-resampler-1.11.2/AUTHORS"
    DESTINATION "${_gm_bundle}/licenses/zita-resampler")
