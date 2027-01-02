// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "product/regions.hpp"
#include "recorder/power_cycle.hpp"

namespace {
bool exclusive(recorder::Event mode) {
    using namespace recorder;
    Camera c;
    if (!c.prepare() || !c.root.start())
        return false;
    bool ok = c.pause_and_power_down() && c.root.dispatch(mode) == Result::Transitioned;
    if (mode == Event::PowerOn)
        ok = ok && c.session.preview.is_active();
    if (mode == Event::ResumeShallow)
        ok = ok && c.session.recording.is_active();
    if (mode == Event::ResumeDeep)
        ok = ok && c.session.paused.is_active();
    return c.root.stop() && ok;
}

bool parallel() {
    using namespace camera;
    using hsm::HistoryEntry;
    Node live{hsm::tree::Composition::Parallel}, capture, storage;
    Regions states;
    states.context.verbose = false;
    if (!states.attach(live, capture, storage) || !live.prepare() ||
        !live.start(HistoryEntry::Deep))
        return false;
    const bool ok = states.preview.is_active() && states.missing.is_active() &&
                    live.dispatch(Event::MediumInserted) == Result::Transitioned &&
                    live.dispatch(Event::StartClip) == Result::Transitioned && live.stop() &&
                    live.start(HistoryEntry::Deep) && states.recording.is_active() &&
                    states.ready.is_active() && live.stop() && live.start() &&
                    states.preview.is_active() && states.missing.is_active() && live.stop() &&
                    live.clear_history(hsm::HistoryScope::Subtree) &&
                    live.start(HistoryEntry::Deep) && states.preview.is_active() &&
                    states.missing.is_active();
    if (live.is_active())
        live.stop();
    return ok;
}
} // namespace

int main() {
    using recorder::Event;
    if (!exclusive(Event::PowerOn) || !exclusive(Event::ResumeShallow) ||
        !exclusive(Event::ResumeDeep) || !parallel())
        return 1;
    std::puts("Normal entry: Preview\nShallow history (H): Clip / Recording\nDeep history (H*): "
              "Clip / Paused\nOrthogonal deep history: (Recording, Ready)");
}
