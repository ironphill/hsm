# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

add_executable(camera_flat
    camera_flat.cpp
    camera_state.hpp
    flat_recording_state.hpp
    preview_state.hpp
    trace.cpp
    trace.hpp
    types.hpp
)
target_link_libraries(camera_flat PRIVATE hsm::hsm)

add_test(NAME camera_flat COMMAND camera_flat)
