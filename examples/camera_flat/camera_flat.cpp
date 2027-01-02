// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "flat_recording.hpp"
#include "preview.hpp"

int main() {
    using namespace recorder;
    Trace trace;
    Node root;
    FlatRecording recording{trace};
    Preview preview{trace, recording};
    recording.finish_at(preview);

    if (!root.add_child(preview) || !root.add_child(recording) || !root.set_initial(preview) ||
        !root.prepare() || !root.start())
        return 1;
    const bool ok = root.active_child() == &preview &&
                    root.dispatch(Event::FinishClip) == Result::Unhandled &&
                    root.dispatch(Event::StartClip) == Result::Transitioned &&
                    recording.is_active() && root.dispatch(Event::FrameReady) == Result::Handled &&
                    root.dispatch(Event::FinishClip) == Result::Transitioned && preview.is_active();
    if (!root.stop() || !ok)
        return 1;
    trace.print("Flat camera");
}
