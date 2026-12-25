// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "clip_session_state.hpp"
#include "off_state.hpp"
#include "on_state.hpp"
#include "paused_state.hpp"
#include "preview_state.hpp"
#include "recording_state.hpp"
#include "root_state.hpp"
#include "trace.h"
#include "types.hpp"

#include <array>
#include <initializer_list>
#include <optional>
#include <string_view>

namespace examples::camera_hierarchical_history {

using Machine = hsm::objects::HierarchicalMachine<Id, Event, 7>;
using CameraHistory = hsm::History<Id, 7>;

template<class Callback>
bool with_machine(Trace& trace, Callback callback)
{
    PreviewState preview{trace};
    RecordingState recording{trace};
    PausedState paused{trace};
    ClipSessionState clip{trace};
    OnState on{trace};
    OffState off;
    RootState root;
    CameraHistory history{std::array{
        Node{Id::On, std::nullopt},          // Previewing
        Node{Id::ClipSession, std::nullopt}, // Recording
        Node{Id::ClipSession, std::nullopt}, // Paused
        Node{Id::On, Id::Recording},         // ClipSession
        Node{Id::Root, Id::Previewing},      // On
        Node{Id::Root, std::nullopt},        // Off
        Node{std::nullopt, Id::Off}          // Root
    }};
    Machine machine{history, {&preview, &recording, &paused, &clip, &on, &off, &root}};
    return callback(machine);
}

// Check a history return after powering off from Paused.
bool run_history(std::string_view title, Event restore, Id expected_leaf,
                 std::initializer_list<Action> expected_entries)
{
    Trace trace;
    return with_machine(trace, [&](Machine& machine) {
        const bool prepared =
            machine.start() &&
            machine.dispatch(Event::ResumeDeep) == Status::Transitioned &&
            machine.active_leaf() == Id::Previewing && // First visit follows defaults.
            machine.dispatch(Event::StartClip) == Status::Transitioned &&
            machine.dispatch(Event::Pause) == Status::Transitioned &&
            machine.dispatch(Event::PowerOff) == Status::Transitioned &&
            machine.active_leaf() == Id::Off &&
            trace.matches({Action::PowerOn, Action::ShowPreview, Action::OpenClip,
                           Action::EnableFrameWrites, Action::SuspendFrameWrites,
                           Action::ShowPaused, Action::CloseClip,
                           Action::PowerDown});
        trace.clear();
        const bool restored = prepared && machine.dispatch(restore) == Status::Transitioned &&
                              machine.active_leaf() == expected_leaf &&
                              trace.matches(expected_entries);
        if (restored) {
            trace.print(title);
        }
        machine.stop();
        return restored;
    });
}

// Compare ordinary, shallow-history, and deep-history entry.
int run()
{
    if (!run_history("Normal return", Event::PowerOn, Id::Previewing,
                     {Action::PowerOn, Action::ShowPreview}) ||
        !run_history("Shallow history", Event::ResumeShallow, Id::Recording,
                     {Action::PowerOn, Action::OpenClip, Action::EnableFrameWrites}) ||
        !run_history("Deep history", Event::ResumeDeep, Id::Paused,
                     {Action::PowerOn, Action::OpenClip, Action::ShowPaused})) {
        return 1;
    }
    return 0;
}

} // namespace examples::camera_hierarchical_history

// Run this example's demonstration.
int main()
{
    return examples::camera_hierarchical_history::run();
}
