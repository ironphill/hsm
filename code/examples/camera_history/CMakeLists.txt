# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

add_executable(camera_history
    camera_history.cpp
    context.hpp
)
target_link_libraries(camera_history PRIVATE hsm::hsm)

add_test(NAME camera_history COMMAND camera_history)
