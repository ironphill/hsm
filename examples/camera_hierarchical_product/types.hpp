// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/object_machine.hpp"

#include <cstddef>

namespace examples::camera_hierarchical_product {

enum class Id { Camera, Off, Powered, Live, Standby };
enum class Event { PowerOn, PowerOff, Sleep, Wake, MediumInserted, MediumRemoved, StartClip };
enum class Capture { Previewing, Recording };
enum class Storage { Missing, Ready };

using State = hsm::objects::State<Id, Event>;
using Reaction = hsm::objects::EventResult<Id>;
using Status = hsm::objects::DispatchResult;
using Node = hsm::TopologyNode<Id>;

} // namespace examples::camera_hierarchical_product
