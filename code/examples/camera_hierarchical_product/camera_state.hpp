// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "trace.hpp"
#include "types.hpp"

namespace examples::camera_hierarchical_product {

// Adapt state callbacks to the camera's simulated hardware context.
class CameraState : public hsm::objects::State<Id, Event> {
public:
    // Store lifecycle actions supplied by a concrete camera state.
    CameraState(Trace& trace, Action entry, Action exit) noexcept
        : trace_(trace), entry_(entry), exit_(exit)
    {
    }

    CameraState(const CameraState&) = default;
    CameraState(CameraState&&) = default;
    CameraState& operator=(const CameraState&) = delete;
    CameraState& operator=(CameraState&&) = delete;
    ~CameraState() override = default;

    // Run the registered camera entry action.
    void on_entry() noexcept override { trace_.add(entry_); }

    // Run the registered camera exit action.
    void on_exit() noexcept override { trace_.add(exit_); }

protected:
    Trace& trace_;

private:
    Action entry_;
    Action exit_;
};

} // namespace examples::camera_hierarchical_product
