// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "camera_state.hpp"

namespace examples::camera_hierarchical_history {

class PausedState final : public CameraState {
public:
    // Pausing leaves the session and its open file active.
    explicit PausedState(Trace& trace) noexcept
        : CameraState(trace, Action::ShowPaused, Action::None)
    {
    }

    PausedState(const PausedState&) = default;
    PausedState(PausedState&&) = default;
    PausedState& operator=(const PausedState&) = delete;
    PausedState& operator=(PausedState&&) = delete;
    ~PausedState() override = default;

    // Resume frame writes or consume an arriving frame while paused.
    Reply handle(const Event& event) noexcept override
    {
        if (event == Event::FrameReady) {
            return Reply::handled();
        }
        return event == Event::Resume ? Reply::go(Id::Recording) : Reply::unhandled();
    }
};

} // namespace examples::camera_hierarchical_history
