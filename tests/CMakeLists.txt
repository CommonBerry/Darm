# SPDX-License-Identifier: MIT

include(FetchContent)

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    # v3.16.1
    GIT_TAG 5010924c4d8e912e64fd64a11819eecacf572c06
)
FetchContent_MakeAvailable(Catch2)

add_executable(darm_test test_main.cpp)
target_link_libraries(
    darm_test
    PRIVATE darm_lib Catch2::Catch2WithMain
)
darm_set_project_warnings(darm_test)
darm_enable_sanitizers(darm_test)

include(Catch)
catch_discover_tests(darm_test)
