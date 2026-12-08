# SPDX-License-Identifier: MIT

function(darm_set_project_warnings target)
    target_compile_options(
        ${target}
        PRIVATE
            $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall;-Wextra;-Werror;-Wpedantic>
            $<$<CXX_COMPILER_ID:MSVC>:/W4;/WX;/permissive->
    )
endfunction()
