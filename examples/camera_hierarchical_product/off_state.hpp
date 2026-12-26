// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"

namespace examples::camera_hierarchical_product {

class OffState final : public State {
public:
    OffState() = default;
    OffState(const OffState&) = default;
    OffState(OffState&&) = default;
    OffState& operator=(const OffState&) = default;
    OffState& operator=(OffState&&) = default;
    ~OffState() override = default;

    // Power on and follow Powered's default entry to Live.
    Reaction handle(const Event& event) noexcept override {
        return event == Event::PowerOn ? Reaction::go(Id::Powered) : Reaction::unhandled();
    }
};

} // namespace examples::camera_hierarchical_product
