# SPDX-License-Identifier: MIT

find_program(
    DARM_CLANG_FORMAT_EXECUTABLE
    NAMES clang-format clang-format-18
)
find_program(
    DARM_CLANG_TIDY_EXECUTABLE
    NAMES clang-tidy clang-tidy-18
)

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
    add_custom_target(
        lint
        COMMAND
            "${DARM_CLANG_TIDY_EXECUTABLE}" -p "${CMAKE_BINARY_DIR}" ${DARM_LINT_SOURCES}
        VERBATIM
    )
else()
    message(WARNING "clang-tidy was not found; lint target is unavailable")
endif()
