# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

add_library(hsm INTERFACE
    hsm/history.hpp
    hsm/object_machine.hpp
    hsm/orthogonal_product.hpp
    hsm/topology.hpp
)
add_library(hsm::hsm ALIAS hsm)

target_include_directories(hsm INTERFACE "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>")
target_compile_features(hsm INTERFACE cxx_std_17)
