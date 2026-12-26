// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/object_machine.hpp"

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
using Link = hsm::TopologyNode<S>;
using Reaction = hsm::objects::EventResult<S>;
using Status = hsm::objects::DispatchResult;

constexpr auto state_count = static_cast<std::size_t>(S::Count);
using Machine = hsm::objects::HierarchicalMachine<S, E, state_count>;

} // namespace examples::camera_clip
