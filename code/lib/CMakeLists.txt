# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

add_library(hsm INTERFACE
    hsm/event_result.hpp
    hsm/flat_machine.hpp
    hsm/hierarchical_machine.hpp
    hsm/history.hpp
    hsm/history_types.hpp
    hsm/object_machine.hpp
    hsm/orthogonal_product.hpp
    hsm/region_types.hpp
    hsm/state.hpp
    hsm/topology.hpp
    hsm/topology_node.hpp
)
add_library(hsm::hsm ALIAS hsm)

target_include_directories(hsm INTERFACE "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>")
target_compile_features(hsm INTERFACE cxx_std_17)
