# SPDX-License-Identifier: MIT

include(FetchContent)

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    # v3.16.1
    GIT_TAG 5010924c4d8e912e64fd64a11819eecacf572c06
)
FetchContent_MakeAvailable(Catch2)

add_executable(darm_test test_main.cpp cli/cli_test.cpp)
target_link_libraries(
    darm_test
    PRIVATE darm_lib Catch2::Catch2WithMain
)
darm_set_project_warnings(darm_test)
darm_enable_sanitizers(darm_test)

include(Catch)
catch_discover_tests(darm_test)

add_test(NAME cli_version COMMAND darm --version)
set_tests_properties(cli_version PROPERTIES PASS_REGULAR_EXPRESSION "darm 0\\.1\\.0")

add_test(NAME cli_help COMMAND darm --help)
set_tests_properties(cli_help PROPERTIES PASS_REGULAR_EXPRESSION "Usage: darm")

add_test(
    NAME cli_not_implemented
    COMMAND
        ${CMAKE_COMMAND}
        -DDARM_CLI=$<TARGET_FILE:darm>
        -DDARM_ARGS=check
        -DDARM_EXPECTED_EXIT_CODE=1
        "-DDARM_EXPECTED_OUTPUT=not implemented"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/RunCliTest.cmake
)

add_test(
    NAME cli_unknown_command
    COMMAND
        ${CMAKE_COMMAND}
        -DDARM_CLI=$<TARGET_FILE:darm>
        -DDARM_ARGS=unknown
        -DDARM_EXPECTED_EXIT_CODE=2
        "-DDARM_EXPECTED_OUTPUT=unknown command"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/RunCliTest.cmake
)
