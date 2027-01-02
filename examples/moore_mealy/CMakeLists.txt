# Copyright (c) 2027 Felix Tsipis
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.20)
project(moore_mealy LANGUAGES CXX)

add_executable(moore_mealy moore_mealy.cpp)
if(TARGET hsm::hsm)
    target_link_libraries(moore_mealy PRIVATE hsm::hsm)
else()
    find_path(HSM_INCLUDE_DIR hsm/tree/state.hpp HINTS "${CMAKE_CURRENT_SOURCE_DIR}/../../include" REQUIRED)
    target_include_directories(moore_mealy PRIVATE "${HSM_INCLUDE_DIR}")
    target_compile_features(moore_mealy PRIVATE cxx_std_17)
endif()
