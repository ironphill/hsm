# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.20)

project(hsm_paper LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(HSM_ENABLE_COVERAGE "Instrument examples and tests for code coverage" OFF)
if(HSM_ENABLE_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$"
       OR CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        message(FATAL_ERROR "HSM_ENABLE_COVERAGE requires GCC or Clang with the GNU-style driver")
    endif()
    add_compile_options(-O0 -g --coverage)
    add_link_options(--coverage)
endif()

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
