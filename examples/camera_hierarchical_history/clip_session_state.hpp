// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "camera_state.hpp"

namespace examples::camera_hierarchical_history {

class ClipSessionState final : public CameraState {
public:
    // Centralize the file and encoder lifetimes on the composite state.
    explicit ClipSessionState(Trace& trace) noexcept
        : CameraState(trace, Action::OpenClip, Action::CloseClip) {}

    ClipSessionState(const ClipSessionState&) = default;
    ClipSessionState(ClipSessionState&&) = default;
    ClipSessionState& operator=(const ClipSessionState&) = delete;
    ClipSessionState& operator=(ClipSessionState&&) = delete;
    ~ClipSessionState() override = default;

    // FinishClip is available to all children of the session.
    Reaction handle(const Event& event) noexcept override {
        return event == Event::FinishClip ? Reaction::go(Id::Previewing) : Reaction::unhandled();
    }

    // Record the transition action after closing the session.
    void on_transition(const Event& event, Id) noexcept override {
        if (event == Event::FinishClip) {
            _trace.add(Action::FinishClip);
        }
    }
};

} // namespace examples::camera_hierarchical_history
