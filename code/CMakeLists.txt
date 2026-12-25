# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.20)

project(hsm_paper LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

add_subdirectory(lib)
add_subdirectory(examples/camera_clip)
add_subdirectory(examples/camera_history)
add_subdirectory(examples/camera_product)
add_subdirectory(examples/camera_hierarchical_product)
add_subdirectory(examples/camera_flat)
add_subdirectory(examples/camera_hierarchical)
add_subdirectory(examples/camera_hierarchical_history)
add_subdirectory(tests)

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT camera_flat)
