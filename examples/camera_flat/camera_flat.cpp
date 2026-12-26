// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "flat_recording_state.hpp"
#include "preview_state.hpp"
#include "trace.h"
#include "types.hpp"

namespace examples::camera_flat {

using Machine = hsm::objects::FlatMachine<Id, Event, 2>;

struct CameraMachine {
    PreviewState preview;
    FlatRecordingState recording;
    Machine machine;

    explicit CameraMachine(Trace& trace) noexcept
        : preview(trace), recording(trace), machine({preview, recording}) {}
};

template<class Callback>
int with_machine(Trace& trace, Callback callback) {
    CameraMachine camera{trace};
    return callback(camera.machine);
}

// Check the two-state camera and its flat lifecycle trace.
int run() {
    Trace trace;
    return with_machine(trace, [&](Machine& machine) {
        const bool passed =
            machine.start(Id::Previewing) &&
            machine.dispatch(Event::FinishClip) == Status::Unhandled &&
            machine.dispatch(Event::StartClip) == Status::Transitioned &&
            machine.current() == Id::Recording &&
            machine.dispatch(Event::FrameReady) == Status::Handled &&
            machine.dispatch(Event::FinishClip) == Status::Transitioned &&
            machine.current() == Id::Previewing &&
            trace.matches({Action::ShowPreview, Action::OpenClip, Action::WriteFrame,
                           Action::CloseClip, Action::ShowPreview});
        machine.stop();
        if (passed) {
            trace.print("Flat camera");
        }
        return passed ? 0 : 1;
    });
}

} // namespace examples::camera_flat

// Run this example's demonstration.
int main() {
    return examples::camera_flat::run();
}
