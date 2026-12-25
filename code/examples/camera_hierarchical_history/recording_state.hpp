// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "camera_state.hpp"

namespace examples::camera_hierarchical_history {

class RecordingState final : public CameraState {
public:
    // The child state controls frame writes during an open clip session.
    explicit RecordingState(Trace& trace) noexcept
        : CameraState(trace, Action::EnableFrameWrites, Action::SuspendFrameWrites)
    {
    }

    RecordingState(const RecordingState&) = default;
    RecordingState(RecordingState&&) = default;
    RecordingState& operator=(const RecordingState&) = delete;
    RecordingState& operator=(RecordingState&&) = delete;
    ~RecordingState() override = default;

    // Handle frames or pauses. Leave session events to the parent.
    Reply handle(const Event& event) noexcept override
    {
        if (event == Event::FrameReady) {
            trace_.add(Action::WriteFrame);
            return Reply::handled();
        }
        return event == Event::Pause ? Reply::go(Id::Paused) : Reply::unhandled();
    }
};

} // namespace examples::camera_hierarchical_history
