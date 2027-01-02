// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "mode.hpp"
#include "region.hpp"
#include "regions.hpp"

int main() {
    using namespace camera;
    using hsm::tree::Composition;
    Node root;
    Mode off{Event::PowerOn},
        powered{Event::PowerOff, Composition::Exclusive, "  Power on", "  Power down"};
    Mode live{Event::Sleep, Composition::Parallel}, standby{Event::Wake};
    Region capture{"  Enter capture region", "  Exit capture region"};
    Region storage{"  Enter storage region", "  Exit storage region"};
    Regions states;
    states.context.verbose = false;
    off.target(powered);
    powered.target(off);
    live.target(standby);
    standby.target(live);
    std::puts("Hierarchical camera with orthogonal capture and storage");
    if (!root.add_child(off) || !root.add_child(powered) || !root.set_initial(off) ||
        !powered.add_child(live) || !powered.add_child(standby) || !powered.set_initial(live) ||
        !states.attach(live, capture, storage) || !root.prepare() || !root.start())
        return 1;

    auto step = [&](Event event, Result result = Result::Transitioned) {
        return states.context.queue.send(root, event) == result;
    };
    const bool ok =
        off.is_active() && step(Event::PowerOn) && live.is_active() &&
        step(Event::StartClip, Result::Unhandled) && step(Event::MediumInserted) &&
        step(Event::StartClip) && states.recording.is_active() && step(Event::MediumRemoved) &&
        states.preview.is_active() && states.missing.is_active() && step(Event::MediumInserted) &&
        step(Event::StartClip) && states.recording.is_active() && step(Event::Sleep) &&
        standby.is_active() && !live.is_active() && step(Event::StartClip, Result::Unhandled) &&
        step(Event::Wake) && states.preview.is_active() && states.missing.is_active() &&
        step(Event::PowerOff) && off.is_active() && !live.is_active();
    return root.stop() && ok ? 0 : 1;
}
