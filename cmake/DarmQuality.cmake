# SPDX-License-Identifier: MIT

find_program(DARM_CLANG_FORMAT_EXECUTABLE NAMES clang-format)
find_program(DARM_CLANG_TIDY_EXECUTABLE NAMES clang-tidy)

function(darm_require_llvm_23 executable tool_name)
    execute_process(
        COMMAND "${executable}" --version
        OUTPUT_VARIABLE tool_version
        ERROR_VARIABLE tool_version_error
        RESULT_VARIABLE tool_version_result
    )
    if(NOT tool_version_result EQUAL 0)
        message(FATAL_ERROR "Could not execute ${tool_name}: ${tool_version_error}")
    endif()

    if(NOT tool_version MATCHES "version 23\\.")
        message(FATAL_ERROR "${tool_name} 23.x is required; found: ${tool_version}")
    endif()
endfunction()

file(
    GLOB_RECURSE DARM_FORMAT_SOURCES
    CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/include/*.h"
    "${PROJECT_SOURCE_DIR}/include/*.hpp"
    "${PROJECT_SOURCE_DIR}/src/*.cc"
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
    "${PROJECT_SOURCE_DIR}/src/*.cxx"
    "${PROJECT_SOURCE_DIR}/src/*.h"
    "${PROJECT_SOURCE_DIR}/src/*.hpp"
    "${PROJECT_SOURCE_DIR}/tests/*.cc"
    "${PROJECT_SOURCE_DIR}/tests/*.cpp"
    "${PROJECT_SOURCE_DIR}/tests/*.cxx"
    "${PROJECT_SOURCE_DIR}/tests/*.h"
    "${PROJECT_SOURCE_DIR}/tests/*.hpp"
)
list(SORT DARM_FORMAT_SOURCES)

file(
    GLOB_RECURSE DARM_LINT_SOURCES
    CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/*.cc"
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
    "${PROJECT_SOURCE_DIR}/src/*.cxx"
    "${PROJECT_SOURCE_DIR}/tests/*.cc"
    "${PROJECT_SOURCE_DIR}/tests/*.cpp"
    "${PROJECT_SOURCE_DIR}/tests/*.cxx"
)
list(SORT DARM_LINT_SOURCES)

if(DARM_CLANG_FORMAT_EXECUTABLE)
    darm_require_llvm_23("${DARM_CLANG_FORMAT_EXECUTABLE}" "clang-format")

    add_custom_target(
        format
        COMMAND "${DARM_CLANG_FORMAT_EXECUTABLE}" --style=file -i ${DARM_FORMAT_SOURCES}
        VERBATIM
    )

    add_custom_target(
        format-check
        COMMAND
            "${DARM_CLANG_FORMAT_EXECUTABLE}" --style=file --dry-run --Werror
            ${DARM_FORMAT_SOURCES}
        VERBATIM
    )
else()
    message(WARNING "clang-format was not found; format targets are unavailable")
endif()

if(DARM_CLANG_TIDY_EXECUTABLE)
    darm_require_llvm_23("${DARM_CLANG_TIDY_EXECUTABLE}" "clang-tidy")

    add_custom_target(
        lint
        COMMAND
            "${DARM_CLANG_TIDY_EXECUTABLE}" -p "${CMAKE_BINARY_DIR}" ${DARM_LINT_SOURCES}
        VERBATIM
    )
else()
    message(WARNING "clang-tidy was not found; lint target is unavailable")
endif()
