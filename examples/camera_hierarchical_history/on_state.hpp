// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "camera_state.hpp"

namespace examples::camera_hierarchical_history {

class OnState final : public CameraState {
public:
    // Keep power on while any descendant is active.
    explicit OnState(Trace& trace) noexcept
        : CameraState(trace, Action::PowerOn, Action::PowerDown) {}

    OnState(const OnState&) = default;
    OnState(OnState&&) = default;
    OnState& operator=(const OnState&) = delete;
    OnState& operator=(OnState&&) = delete;
    ~OnState() override = default;

    // Allow PowerOff from any operating state.
    Reaction handle(const Event& event) noexcept override {
        return event == Event::PowerOff ? Reaction::go(Id::Off) : Reaction::unhandled();
    }
};

} // namespace examples::camera_hierarchical_history
