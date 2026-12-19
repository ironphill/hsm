// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/object_machine.hpp"

#include <cstddef>

namespace examples::camera_hierarchical {

enum class CameraStateId : std::size_t {
    Previewing, Recording, Paused, ClipSession, On
};
enum class CameraEvent {
    StartClip, FrameReady, FinishClip, Pause, Resume
};

using Id = CameraStateId;
using Event = CameraEvent;
using Reply = hsm::objects::EventResult<Id>;
using Status = hsm::objects::DispatchResult;
using Node = hsm::TopologyNode<Id>;

} // namespace examples::camera_hierarchical
