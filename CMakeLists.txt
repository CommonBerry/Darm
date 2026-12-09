# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.25)

project(
    darm
    VERSION 0.1.0
    DESCRIPTION "An embeddable programming language for games"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)
include(cmake/DarmSanitizers.cmake)
include(cmake/DarmWarnings.cmake)

configure_file(
    cmake/version.hpp.in
    ${PROJECT_BINARY_DIR}/generated/darm/version.hpp
    @ONLY
)

add_subdirectory(src)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

include(cmake/DarmQuality.cmake)
