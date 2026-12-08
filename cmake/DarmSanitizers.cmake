# SPDX-License-Identifier: MIT

option(DARM_ENABLE_SANITIZERS "Enable address and undefined-behavior sanitizers" OFF)

function(darm_enable_sanitizers target)
    if(NOT DARM_ENABLE_SANITIZERS)
        return()
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT WIN32)
        target_compile_options(
            ${target}
            PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    else()
        message(
            FATAL_ERROR
            "DARM_ENABLE_SANITIZERS requires GCC or Clang on a non-Windows platform"
        )
    endif()
endfunction()
