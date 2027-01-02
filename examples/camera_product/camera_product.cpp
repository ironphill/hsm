// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "regions.hpp"

int main() {
    using namespace camera;
    Node live{hsm::tree::Composition::Parallel};
    Node capture, storage;
    Regions states;
    if (!states.attach(live, capture, storage) || !live.prepare() || !live.start())
        return 1;
    auto& queue = states.context.queue;
    const bool ok =
        states.preview.is_active() && states.missing.is_active() &&
        queue.send(live, Event::StartClip) == Result::Unhandled &&
        queue.send(live, Event::MediumInserted) == Result::Transitioned &&
        states.ready.is_active() && queue.send(live, Event::StartClip) == Result::Transitioned &&
        states.recording.is_active() && queue.send(live, Event::FrameReady) == Result::Handled &&
        queue.send(live, Event::MediumRemoved) == Result::Transitioned &&
        states.preview.is_active() && states.missing.is_active();
    return live.stop() && ok ? 0 : 1;
}
