// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"

namespace examples::camera_hierarchical_product {

class StandbyState final : public State {
public:
    StandbyState() = default;
    StandbyState(const StandbyState&) = default;
    StandbyState(StandbyState&&) = default;
    StandbyState& operator=(const StandbyState&) = default;
    StandbyState& operator=(StandbyState&&) = default;
    ~StandbyState() override = default;

    // Wake into Live and start both regions.
    Reaction handle(const Event& event) noexcept override {
        return event == Event::Wake ? Reaction::go(Id::Live) : Reaction::unhandled();
    }
};

} // namespace examples::camera_hierarchical_product
