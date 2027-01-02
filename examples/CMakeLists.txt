# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

foreach(name IN ITEMS flat hierarchical hierarchical_history clip product hierarchical_product history)
    set(target camera_${name})
    add_subdirectory(${target})
    add_test(NAME ${target} COMMAND ${CMAKE_COMMAND}
        "-DPROGRAM=$<TARGET_FILE:${target}>"
        "-DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/../tests/traces/${target}.txt"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../tests/check_trace.cmake")
    set_tests_properties(${target} PROPERTIES LABELS camera-example TIMEOUT 10)
endforeach()

add_subdirectory(moore_mealy)
add_test(NAME moore_mealy COMMAND moore_mealy)
set_tests_properties(moore_mealy PROPERTIES LABELS detector-example TIMEOUT 10)
