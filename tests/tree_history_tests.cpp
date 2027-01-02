// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "tree_probe.hpp"

namespace {
using namespace tree_test;
void depth_and_clearing() {
    Probe root, on, off, preview, clip, recording, paused;
    link(root, on, off);
    link(on, preview, clip);
    link(clip, recording, paused);
    start(root);
    preview.go(paused);
    paused.go(off);
    auto restore = [&](HistoryEntry mode, const Node& expected) {
        off.go(on, TransitionKind::External, mode);
        HSM_CHECK(root.dispatch(1) == Result::Transitioned && expected.is_active());
    };
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && paused.is_active());
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && off.is_active());
    restore(HistoryEntry::Deep, paused);
    HSM_CHECK(root.dispatch(0) == Result::Transitioned);
    restore(HistoryEntry::Shallow, recording);
    recording.go(paused);
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && root.dispatch(0) == Result::Transitioned);
    HSM_CHECK(on.clear_history() && off.is_active());
    restore(HistoryEntry::Deep, preview);
    preview.go(clip, TransitionKind::External, HistoryEntry::Deep);
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && paused.is_active());
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && on.clear_history(HistoryScope::Subtree));
    off.go(clip, TransitionKind::External, HistoryEntry::Deep);
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && recording.is_active() && root.stop());
}

void simultaneous_restore() {
    Pair p;
    p.a.go(p.b);
    p.c.go(p.d);
    HSM_CHECK(p.root.dispatch(0) == Result::Transitioned);
    HSM_CHECK(p.root.stop() && p.root.start(HistoryEntry::Deep));
    leaves(p.root, {&p.b, &p.d});
    HSM_CHECK(p.root.stop() && p.left.clear_history() && p.root.start(HistoryEntry::Deep));
    leaves(p.root, {&p.a, &p.d});
    HSM_CHECK(p.root.stop() && p.root.start(HistoryEntry::Shallow));
    leaves(p.root, {&p.a, &p.c});
    HSM_CHECK(p.root.dispatch(0) == Result::Transitioned && p.root.stop() && p.root.start());
    leaves(p.root, {&p.a, &p.c});
}

void same_step_reentry() {
    Pair p;
    p.a.go(p.b);
    p.c.go(p.d);
    HSM_CHECK(p.root.dispatch(0) == Result::Transitioned);
    p.root.go(p.root, TransitionKind::External, HistoryEntry::Deep);
    p.log.clear();
    HSM_CHECK(p.root.dispatch(0) == Result::Transitioned &&
              p.log.matches({-7, -5, -4, -2, -1, 101, 1, 2, 4, 5, 7}));
    leaves(p.root, {&p.b, &p.d});
}

void failed_plan_preserves_saved_branch() {
    Probe root{Composition::Parallel}, capture, clip, recording, paused, preview, storage;
    HSM_CHECK(root.add_child(capture) && root.add_child(storage));
    link(capture, clip, preview);
    link(clip, recording, paused);
    start(root);

    recording.go(paused);
    paused.go(preview);
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && paused.is_active());
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && preview.is_active());

    // Stage a history entry, then reject the entire step because storage exits the root.
    preview.go(clip, TransitionKind::External, HistoryEntry::Deep);
    storage.go(root);
    HSM_CHECK(root.dispatch(0) == Result::Conflict);
    leaves(root, {&preview, &storage});
    HSM_CHECK(preview.effects == 0 && storage.effects == 0);

    storage.decline();
    HSM_CHECK(root.dispatch(0) == Result::Transitioned);
    leaves(root, {&paused, &storage});
    HSM_CHECK(root.stop());
}

void most_recent_exit_wins() {
    Probe root, on, off, first, second;
    link(root, on, off);
    link(on, first, second);
    start(root);
    first.go(second);
    on.go(off);
    off.go(on, TransitionKind::External, HistoryEntry::Deep);
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && second.is_active());
    HSM_CHECK(root.dispatch(1) == Result::Transitioned && off.is_active());
    HSM_CHECK(root.dispatch(2) == Result::Transitioned && second.is_active());
    second.go(first);
    first.decline();
    HSM_CHECK(root.dispatch(3) == Result::Transitioned && first.is_active());
    HSM_CHECK(root.dispatch(4) == Result::Transitioned && off.is_active());
    HSM_CHECK(root.dispatch(5) == Result::Transitioned && first.is_active());
    HSM_CHECK(root.stop());
}

} // namespace

int main(int argc, char** argv) {
    return hsm_test::run(argc, argv,
                         {HSM_TEST_CASE(most_recent_exit_wins), HSM_TEST_CASE(depth_and_clearing),
                          HSM_TEST_CASE(simultaneous_restore), HSM_TEST_CASE(same_step_reentry),
                          HSM_TEST_CASE(failed_plan_preserves_saved_branch)});
}
