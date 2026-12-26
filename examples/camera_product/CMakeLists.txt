# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

add_executable(camera_product
    camera_product.cpp
    camera_context.cpp
    camera_context.hpp
    types.hpp
)
target_link_libraries(camera_product PRIVATE hsm::hsm)

add_test(NAME camera_product COMMAND camera_product)
