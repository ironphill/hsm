# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

add_executable(camera_hierarchical_history
    camera_hierarchical_history.cpp
    camera_state.hpp
    clip_session_state.hpp
    off_state.hpp
    on_state.hpp
    paused_state.hpp
    preview_state.hpp
    recording_state.hpp
    root_state.hpp
    trace.cpp
    trace.hpp
    types.hpp
)
target_link_libraries(camera_hierarchical_history PRIVATE hsm::hsm)

add_test(NAME camera_hierarchical_history COMMAND camera_hierarchical_history)
