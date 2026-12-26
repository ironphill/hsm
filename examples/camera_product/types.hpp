// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

namespace examples::camera_product {

enum class Capture { Previewing, Recording };
enum class Storage { Missing, Ready };
enum class Event {
    MediumInserted,
    StartClip,
    FrameReady,
    MediumRemoved,
    ClipInterrupted,
    StorageUnavailable
};

enum class Action : unsigned char {
    ShowPreview,
    StopClipFrames,
    WriteClipFrame,
    MarkClipInterrupted,
    DisableClipControl,
    OpenClip,
    FlagClipForRecovery,
    StorageReady,
    StorageMissing
};

// Return the display label for an action.
const char* action_name(Action action) noexcept;

} // namespace examples::camera_product
