# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

add_executable(camera_clip
    camera_clip.cpp
    clip_model.hpp
    clip_state.cpp
    clip_state.hpp
    rule.hpp
    state_actions.hpp
    step.hpp
    types.hpp
)
target_link_libraries(camera_clip PRIVATE hsm::hsm)

add_test(NAME camera_clip COMMAND camera_clip)
