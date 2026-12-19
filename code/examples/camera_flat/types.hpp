// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/object_machine.hpp"

#include <cstddef>

namespace examples::camera_flat {

enum class CameraStateId : std::size_t {
    Previewing, Recording
};
enum class CameraEvent {
    StartClip, FrameReady, FinishClip
};

using Id = CameraStateId;
using Event = CameraEvent;
using Reply = hsm::objects::EventResult<Id>;
using Status = hsm::objects::DispatchResult;

} // namespace examples::camera_flat
