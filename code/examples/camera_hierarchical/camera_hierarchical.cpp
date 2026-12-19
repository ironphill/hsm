// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "clip_session_state.hpp"
#include "paused_state.hpp"
#include "preview_state.hpp"
#include "recording_state.hpp"
#include "root_state.hpp"
#include "trace.hpp"
#include "types.hpp"

#include <array>
#include <optional>

namespace examples::camera_hierarchical {

// Check sibling transitions and a parent-owned exit without history.
int run()
{
    Trace trace;
    PreviewState preview{trace};
    RecordingState recording{trace};
    PausedState paused{trace};
    ClipSessionState clip{trace};
    RootState on;
    const hsm::Topology model{std::array{
        Node{Id::On, std::nullopt},          // Previewing
        Node{Id::ClipSession, std::nullopt}, // Recording
        Node{Id::ClipSession, std::nullopt}, // Paused
        Node{Id::On, Id::Recording},       // ClipSession
        Node{std::nullopt, Id::Previewing}  // On
    }};
    hsm::objects::HierarchicalMachine<Id, Event, 5> machine{
        model, {&preview, &recording, &paused, &clip, &on}
    };

    const bool passed =
        machine.start() &&
        machine.dispatch(Event::StartClip) == Status::Transitioned &&
        machine.dispatch(Event::Pause) == Status::Transitioned &&
        machine.active_leaf() == Id::Paused &&
        machine.dispatch(Event::FrameReady) == Status::Handled &&
        machine.dispatch(Event::FinishClip) == Status::Transitioned &&
        machine.active_leaf() == Id::Previewing &&
        trace.matches({Action::ShowPreview, Action::OpenClip, Action::EnableFrameWrites,
                       Action::SuspendFrameWrites, Action::ShowPaused,
                       Action::CloseClip, Action::FinishClip, Action::ShowPreview});
    machine.stop();
    if (passed) {
        trace.print("Hierarchical camera");
    }
    return passed ? 0 : 1;
}

} // namespace examples::camera_hierarchical

// Run this example's demonstration.
int main()
{
    return examples::camera_hierarchical::run();
}
