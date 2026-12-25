// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "camera_state.hpp"

namespace examples::camera_hierarchical_history {

class PreviewState final : public CameraState {
public:
    // Configure the preview entry action.
    explicit PreviewState(Trace& trace) noexcept
        : CameraState(trace, Action::ShowPreview, Action::None)
    {
    }

    PreviewState(const PreviewState&) = default;
    PreviewState(PreviewState&&) = default;
    PreviewState& operator=(const PreviewState&) = delete;
    PreviewState& operator=(PreviewState&&) = delete;
    ~PreviewState() override = default;

    // Handle StartClip by targeting ClipSession.
    Reply handle(const Event& event) noexcept override
    {
        return event == Event::StartClip ? Reply::go(Id::ClipSession) : Reply::unhandled();
    }
};

} // namespace examples::camera_hierarchical_history
