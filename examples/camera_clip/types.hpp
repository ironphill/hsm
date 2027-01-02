// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>

namespace examples::camera_clip {

enum class StateId : std::size_t {
    Recorder,
    Previewing,
    ClipSession,
    Preparing,
    Recording,
    Paused,
    CameraFault,
    Count
};

enum class Event {
    StartClip,
    EncoderReady,
    FrameReady,
    PauseRequested,
    ResumeRequested,
    FinishClip,
    EncoderFault,
    ResetFault
};

using S = StateId;
using E = Event;
constexpr auto state_count = static_cast<std::size_t>(S::Count);

} // namespace examples::camera_clip
