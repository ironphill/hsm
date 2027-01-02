// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "rule.hpp"
#include "state_actions.hpp"
#include "types.hpp"

#include <array>
#include <optional>

namespace examples::camera_clip {

inline constexpr std::array state_actions{
    StateActions{},
    StateActions{"Show live preview"},
    StateActions{"Open video file and start encoder", "Stop encoder and finalize video file"},
    StateActions{"Wait for the encoder to become ready"},
    StateActions{"Enable frame writes", "Suspend frame writes"},
    StateActions{"Mark clip paused"},
    StateActions{"Report camera recording fault"}};

static_assert(state_actions.size() == state_count);

inline constexpr std::array rules{
    Rule{S::Previewing, E::StartClip, S::ClipSession},
    Rule{S::Preparing, E::EncoderReady, S::Recording},
    Rule{S::Recording, E::FrameReady, std::nullopt, "Encode and write video frame"},
    Rule{S::Recording, E::PauseRequested, S::Paused},
    Rule{S::Paused, E::FrameReady, std::nullopt},
    Rule{S::Paused, E::ResumeRequested, S::Recording},
    Rule{S::ClipSession, E::FinishClip, S::Previewing},
    Rule{S::ClipSession, E::EncoderFault, S::CameraFault, "Log clip interruption"},
    Rule{S::CameraFault, E::ResetFault, S::Previewing}};

} // namespace examples::camera_clip
