// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "session.hpp"
int main() {
    using namespace recorder;
    Trace trace;
    Node on;
    Session camera{trace};
    if (!camera.attach(on) || !on.prepare() || !on.start())
        return 1;
    const bool ok =
        on.dispatch(Event::StartClip) == Result::Transitioned &&
        on.dispatch(Event::Pause) == Result::Transitioned && camera.paused.is_active() &&
        on.dispatch(Event::FrameReady) == Result::Handled &&
        on.dispatch(Event::FinishClip) == Result::Transitioned && camera.preview.is_active();
    if (!on.stop() || !ok)
        return 1;
    trace.print("Hierarchical camera");
}
