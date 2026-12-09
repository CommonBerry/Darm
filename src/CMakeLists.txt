# SPDX-License-Identifier: MIT

add_library(darm_lib STATIC darm.cpp cli/cli.cpp)
set_target_properties(darm_lib PROPERTIES OUTPUT_NAME darm)
target_include_directories(
    darm_lib
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/generated>
)
darm_set_project_warnings(darm_lib)
darm_enable_sanitizers(darm_lib)

add_executable(darm cli/main.cpp)
target_link_libraries(darm PRIVATE darm_lib)
darm_set_project_warnings(darm)
darm_enable_sanitizers(darm)
