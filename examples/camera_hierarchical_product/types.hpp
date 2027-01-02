// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "broadcast.hpp"
#include <cstdio>
namespace camera {
enum class Event {
    PowerOn,
    PowerOff,
    Sleep,
    Wake,
    MediumInserted,
    MediumRemoved,
    StartClip,
    FrameReady,
    ClipInterrupted,
    StorageUnavailable
};
using Node = hsm::tree::State<Event>;
using Result = hsm::tree::DispatchResult;
struct Context {
    Broadcast<Event> queue;
    bool verbose = true;
    void log(const char* action) const noexcept {
        if (verbose)
            std::puts(action);
    }
};
} // namespace camera
