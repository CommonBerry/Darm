# SPDX-License-Identifier: MIT

foreach(required_variable IN ITEMS DARM_CLI DARM_EXPECTED_EXIT_CODE DARM_EXPECTED_OUTPUT)
    if(NOT DEFINED ${required_variable})
        message(FATAL_ERROR "Missing required variable: ${required_variable}")
    endif()
endforeach()

execute_process(
    COMMAND "${DARM_CLI}" ${DARM_ARGS}
    RESULT_VARIABLE actual_exit_code
    OUTPUT_VARIABLE standard_output
    ERROR_VARIABLE standard_error
)

if(NOT actual_exit_code EQUAL DARM_EXPECTED_EXIT_CODE)
    message(
        FATAL_ERROR
        "Expected exit code ${DARM_EXPECTED_EXIT_CODE}, got ${actual_exit_code}"
    )
endif()

set(combined_output "${standard_output}${standard_error}")
if(NOT combined_output MATCHES "${DARM_EXPECTED_OUTPUT}")
    message(
        FATAL_ERROR
        "Output did not match '${DARM_EXPECTED_OUTPUT}': ${combined_output}"
    )
endif()
