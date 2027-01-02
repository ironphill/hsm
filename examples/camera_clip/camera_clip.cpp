// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "clip_state.hpp"

int main() {
    using namespace clip;
    using Result = hsm::tree::DispatchResult;
    std::array<ClipState, state_count> nodes;
    auto state = [&](S id) -> ClipState& { return nodes[static_cast<std::size_t>(id)]; };
    auto& root = state(S::Recorder);
    auto& session = state(S::ClipSession);
    for (std::size_t i = 0; i < nodes.size(); ++i)
        nodes[i].configure(static_cast<S>(i), nodes);
    if (!root.add_child(state(S::Previewing)) || !root.add_child(session) ||
        !root.add_child(state(S::CameraFault)) || !root.set_initial(state(S::Previewing)) ||
        !session.add_child(state(S::Preparing)) || !session.add_child(state(S::Recording)) ||
        !session.add_child(state(S::Paused)) || !session.set_initial(state(S::Preparing)) ||
        !root.prepare() || !root.start())
        return 1;
    auto step = [&](E event, S expected, Result result = Result::Transitioned) {
        return root.dispatch(event) == result && state(expected).is_active();
    };
    const bool ok = step(E::StartClip, S::Preparing) && step(E::EncoderReady, S::Recording) &&
                    step(E::FrameReady, S::Recording, Result::Handled) &&
                    step(E::PauseRequested, S::Paused) &&
                    step(E::FrameReady, S::Paused, Result::Handled) &&
                    step(E::EncoderFault, S::CameraFault) && step(E::ResetFault, S::Previewing);
    return root.stop() && ok ? 0 : 1;
}
