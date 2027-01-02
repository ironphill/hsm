// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/tree/state.hpp"
#include "trace.h"

namespace recorder {
using Result = hsm::tree::DispatchResult;
enum class Event { StartClip, FrameReady, Pause, Resume, FinishClip };
using Node = hsm::tree::State<Event>;
} // namespace recorder
