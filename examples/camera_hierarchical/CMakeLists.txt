# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.20)
project(camera_hierarchical LANGUAGES CXX)

add_executable(camera_hierarchical camera_hierarchical.cpp trace.cpp)
if(TARGET hsm::hsm)
    target_link_libraries(camera_hierarchical PRIVATE hsm::hsm)
else()
    find_path(HSM_INCLUDE_DIR hsm/tree/state.hpp HINTS "${CMAKE_CURRENT_SOURCE_DIR}/../../include" REQUIRED)
    target_include_directories(camera_hierarchical PRIVATE "${HSM_INCLUDE_DIR}")
    target_compile_features(camera_hierarchical PRIVATE cxx_std_17)
endif()
