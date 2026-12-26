// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "trace.h"
#include "types.hpp"

namespace examples::camera_hierarchical_history {

// Adapt state callbacks to the camera's simulated hardware context.
class CameraState : public hsm::objects::State<Id, Event> {
public:
    // Store lifecycle actions supplied by a concrete camera state.
    CameraState(Trace& trace, Action entry, Action exit) noexcept
        : _trace(trace), _entry(entry), _exit(exit) {}

    CameraState(const CameraState&) = default;
    CameraState(CameraState&&) = default;
    CameraState& operator=(const CameraState&) = delete;
    CameraState& operator=(CameraState&&) = delete;
    ~CameraState() override = default;

    // Run the registered camera entry action.
    void on_entry() noexcept override { _trace.add(_entry); }

    // Run the registered camera exit action.
    void on_exit() noexcept override { _trace.add(_exit); }

protected:
    Trace& _trace;

private:
    Action _entry;
    Action _exit;
};

} // namespace examples::camera_hierarchical_history
