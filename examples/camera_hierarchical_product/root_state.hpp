// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"

namespace examples::camera_hierarchical_product {

class RootState final : public State {
public:
    RootState() = default;
    RootState(const RootState&) = default;
    RootState(RootState&&) = default;
    RootState& operator=(const RootState&) = default;
    RootState& operator=(RootState&&) = default;
    ~RootState() override = default;

    // Leave events unhandled at the structural root.
    Reaction handle(const Event&) noexcept override { return {}; }
};

} // namespace examples::camera_hierarchical_product
