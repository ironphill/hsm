// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "camera_state.hpp"

namespace examples::camera_hierarchical_product {

class PoweredState final : public CameraState {
public:
    // Keep the device powered while either Live or Standby is active.
    explicit PoweredState(Trace& trace) noexcept
        : CameraState(trace, Action::PowerOn, Action::PowerDown)
    {
    }

    PoweredState(const PoweredState&) = default;
    PoweredState(PoweredState&&) = default;
    PoweredState& operator=(const PoweredState&) = delete;
    PoweredState& operator=(PoweredState&&) = delete;
    ~PoweredState() override = default;

    // Handle PowerOff for all descendants of Powered.
    Reply handle(const Event& event) noexcept override
    {
        return event == Event::PowerOff ? Reply::go(Id::Off) : Reply::unhandled();
    }
};

} // namespace examples::camera_hierarchical_product
