// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "clip_model.hpp"
#include "clip_state.hpp"
#include "step.hpp"

#include <array>
#include <cstddef>

namespace examples::camera_clip {

constexpr std::array scenario{
    Step{E::StartClip, Status::Transitioned, S::Preparing},
    Step{E::EncoderReady, Status::Transitioned, S::Recording},
    Step{E::FrameReady, Status::Handled, S::Recording},
    Step{E::PauseRequested, Status::Transitioned, S::Paused},
    Step{E::FrameReady, Status::Handled, S::Paused},
    Step{E::EncoderFault, Status::Transitioned, S::CameraFault},
    Step{E::ResetFault, Status::Transitioned, S::Previewing}
};

// Run the library manager through a clip, a pause, and fault recovery.
int run()
{
    const hsm::Topology model{links};
    std::array<ClipState, state_count> states{
        ClipState{S::Recorder}, ClipState{S::Previewing}, ClipState{S::ClipSession},
        ClipState{S::Preparing}, ClipState{S::Recording}, ClipState{S::Paused},
        ClipState{S::CameraFault}
    };
    Machine::Registry registry{};
    for (std::size_t i = 0; i < states.size(); ++i) {
        registry[i] = &states[i];
    }
    Machine machine{model, registry};

    if (!machine.start()) {
        return 1;
    }
    for (const auto& step : scenario) {
        if (machine.dispatch(step.event) != step.result ||
            machine.active_leaf() != step.leaf) {
            machine.stop();
            return 1;
        }
    }
    return machine.stop() ? 0 : 1;
}

} // namespace examples::camera_clip

// Run this example's demonstration.
int main()
{
    return examples::camera_clip::run();
}
