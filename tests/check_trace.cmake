# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

execute_process(COMMAND "${PROGRAM}" RESULT_VARIABLE status OUTPUT_VARIABLE actual)
if(NOT status STREQUAL "0")
    message(FATAL_ERROR "${PROGRAM} exited with ${status}")
endif()
file(READ "${EXPECTED}" expected)
string(REPLACE "\r\n" "\n" expected "${expected}")
if(NOT actual STREQUAL expected)
    message(FATAL_ERROR "Expected\n${expected}Observed\n${actual}")
endif()
message("${actual}")
