# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

add_executable(camera_hierarchical_product
    camera_hierarchical_product.cpp
    camera_state.hpp
    live_state.hpp
    off_state.hpp
    powered_state.hpp
    product.hpp
    root_state.hpp
    standby_state.hpp
    trace.cpp
    trace.hpp
    types.hpp
)
target_link_libraries(camera_hierarchical_product PRIVATE hsm::hsm)

add_test(NAME camera_hierarchical_product COMMAND camera_hierarchical_product)
