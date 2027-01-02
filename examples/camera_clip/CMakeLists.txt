# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.20)
project(camera_clip LANGUAGES CXX)

add_executable(camera_clip camera_clip.cpp)
if(TARGET hsm::hsm)
    target_link_libraries(camera_clip PRIVATE hsm::hsm)
else()
    find_path(HSM_INCLUDE_DIR hsm/tree/state.hpp HINTS "${CMAKE_CURRENT_SOURCE_DIR}/../../include" REQUIRED)
    target_include_directories(camera_clip PRIVATE "${HSM_INCLUDE_DIR}")
    target_compile_features(camera_clip PRIVATE cxx_std_17)
endif()
