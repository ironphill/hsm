// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "camera_state.hpp"

namespace examples::camera_flat {

class FlatRecordingState final : public CameraState {
public:
    // The flat recording state owns the whole encoder and file lifetime.
    explicit FlatRecordingState(Trace& trace) noexcept
        : CameraState(trace, Action::OpenClip, Action::CloseClip) {}

    FlatRecordingState(const FlatRecordingState&) = default;
    FlatRecordingState(FlatRecordingState&&) = default;
    FlatRecordingState& operator=(const FlatRecordingState&) = delete;
    FlatRecordingState& operator=(FlatRecordingState&&) = delete;
    ~FlatRecordingState() override = default;

    // Write a frame in place or finish the clip and return to preview.
    Reaction handle(const Event& event) noexcept override {
        if (event == Event::FrameReady) {
            _trace.add(Action::WriteFrame);
            return Reaction::handled();
        }
        return event == Event::FinishClip ? Reaction::go(Id::Previewing) : Reaction::unhandled();
    }
};

} // namespace examples::camera_flat
