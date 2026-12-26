// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/object_machine.hpp"

#include <cstddef>

namespace examples::camera_hierarchical_history {

enum class CameraStateId : std::size_t {
    Previewing,
    Recording,
    Paused,
    ClipSession,
    On,
    Off,
    Root
};
enum class CameraEvent {
    StartClip,
    FrameReady,
    FinishClip,
    Pause,
    Resume,
    PowerOff,
    PowerOn,
    ResumeShallow,
    ResumeDeep
};

using Id = CameraStateId;
using Event = CameraEvent;
using Reaction = hsm::objects::EventResult<Id>;
using Status = hsm::objects::DispatchResult;
using Node = hsm::TopologyNode<Id>;

} // namespace examples::camera_hierarchical_history
