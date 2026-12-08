# SPDX-License-Identifier: MIT

add_executable(darm_test test_main.cpp)
target_link_libraries(darm_test PRIVATE darm_lib)
darm_set_project_warnings(darm_test)
darm_enable_sanitizers(darm_test)
