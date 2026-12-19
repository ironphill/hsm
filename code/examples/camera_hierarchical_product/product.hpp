// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "trace.hpp"
#include "types.hpp"

#include "hsm/orthogonal_product.hpp"

namespace examples::camera_hierarchical_product {

using Product = hsm::OrthogonalProduct<Event, Trace, Capture, Storage>;
using Configuration = Product::Configuration;

} // namespace examples::camera_hierarchical_product
