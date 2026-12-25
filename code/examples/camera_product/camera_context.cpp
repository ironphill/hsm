// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "camera_context.hpp"

#include <cassert>

namespace examples::camera_product {

// Translate a stored action to its display label.
const char* action_name(Action action) noexcept {
    switch (action) {
    case Action::ShowPreview:
        return "Show preview";
    case Action::StopClipFrames:
        return "Stop accepting clip frames";
    case Action::WriteClipFrame:
        return "Write clip frame";
    case Action::MarkClipInterrupted:
        return "Mark clip interrupted";
    case Action::DisableClipControl:
        return "Disable clip recording control";
    case Action::OpenClip:
        return "Open clip";
    case Action::FlagClipForRecovery:
        return "Flag clip for recovery";
    case Action::StorageReady:
        return "Storage ready";
    case Action::StorageMissing:
        return "Storage missing";
    }
    return "Unknown action";
}

void CameraContext::log(Action operation) noexcept {
    if (size == trace.size()) {
        trace_full = true;
        return;
    }
    trace[size++] = operation;
}

void CameraContext::post(Event event) noexcept {
    if (count == posted.size()) {
        broadcast_failed = true;
        return;
    }
    posted[(first + count) % posted.size()] = event;
    ++count;
}

Event CameraContext::take() noexcept {
    assert(count != 0);
    const Event event = posted[first];
    first = (first + 1) % posted.size();
    --count;
    return event;
}

} // namespace examples::camera_product
