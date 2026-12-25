// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "camera_state.hpp"

namespace examples::camera_flat {

class FlatRecordingState final : public CameraState {
public:
    // The flat recording state owns the whole encoder and file lifetime.
    explicit FlatRecordingState(Trace& trace) noexcept
        : CameraState(trace, Action::OpenClip, Action::CloseClip)
    {
    }

    FlatRecordingState(const FlatRecordingState&) = default;
    FlatRecordingState(FlatRecordingState&&) = default;
    FlatRecordingState& operator=(const FlatRecordingState&) = delete;
    FlatRecordingState& operator=(FlatRecordingState&&) = delete;
    ~FlatRecordingState() override = default;

    // Write a frame in place or finish the clip and return to preview.
    Reply handle(const Event& event) noexcept override
    {
        if (event == Event::FrameReady) {
            trace_.add(Action::WriteFrame);
            return Reply::handled();
        }
        return event == Event::FinishClip ? Reply::go(Id::Previewing) : Reply::unhandled();
    }
};

} // namespace examples::camera_flat
