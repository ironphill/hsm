// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "tree_probe.hpp"

namespace {
using namespace tree_test;
void snapshot_and_order() {
    for (bool reverse : {false, true}) {
        Pair p(reverse);
        p.log.clear();
        p.a.go(p.b);
        p.c.go(p.d);
        p.a.observe = &p.c;
        p.c.observe = &p.a;
        p.b.observe = &p.d;
        p.d.observe = &p.b;
        HSM_CHECK(p.root.dispatch(0) == Result::Transitioned);
        HSM_CHECK(p.a.visible && p.c.visible && p.b.visible && p.d.visible);
        HSM_CHECK(reverse ? p.log.matches({-3, -6, 106, 103, 7, 4})
                          : p.log.matches({-6, -3, 103, 106, 4, 7}));
        HSM_CHECK(!p.root.calls && !p.left.calls && !p.right.calls);
        if (reverse)
            leaves(p.root, {&p.d, &p.b});
        else
            leaves(p.root, {&p.b, &p.d});
    }
}

void mixed_reactions_and_fallback() {
    Pair p;
    HSM_CHECK(p.root.dispatch(0) == Result::Unhandled && p.root.calls == 1);
    p.root.consume();
    HSM_CHECK(p.root.dispatch(0) == Result::Handled && p.root.calls == 2);
    p.a.consume();
    p.c.go(p.d);
    p.log.clear();
    HSM_CHECK(p.root.dispatch(0) == Result::Transitioned && p.log.matches({-6, 203, 106, 7}));
    HSM_CHECK(p.root.calls == 2 && p.left.calls == 2 && p.right.calls == 2);
    leaves(p.root, {&p.a, &p.d});
    p.a.go(p.left);
    p.log.clear();
    HSM_CHECK(p.root.dispatch(0) == Result::Transitioned && p.log.matches({-3, -2, 103, 2, 3}));
    leaves(p.root, {&p.a, &p.d});
}

void conflicting_exit_is_atomic() {
    for (bool reverse : {false, true}) {
        Probe root, off, live{Composition::Parallel}, capture, storage, recording, preview, ready,
            missing;
        link(root, live, off);
        HSM_CHECK(live.add_child(reverse ? storage : capture) &&
                  live.add_child(reverse ? capture : storage));
        link(capture, recording, preview);
        link(storage, ready, missing);
        start(root);
        recording.go(preview);
        ready.go(off);
        HSM_CHECK(root.dispatch(0) == Result::Conflict);
        recording.consume();
        HSM_CHECK(root.dispatch(0) == Result::Conflict);
        HSM_CHECK(!recording.effects && !ready.effects && recording.is_active() &&
                  ready.is_active());
        recording.decline();
        HSM_CHECK(root.dispatch(0) == Result::Transitioned && off.is_active() &&
                  !recording.is_active());
        HSM_CHECK(root.stop());
    }
}

void invalid_peer_cancels_step() {
    Pair p;
    p.a.go(p.b);
    p.c.go(p.b);
    p.log.clear();
    HSM_CHECK(p.root.dispatch(0) == Result::InvalidTransition && p.log.matches({}));
    p.c.go(p.c, TransitionKind::Local);
    HSM_CHECK(p.root.dispatch(0) == Result::InvalidTransition && !p.a.effects);
    leaves(p.root, {&p.a, &p.c});
    p.a.decline();
    p.c.decline();
    p.root.go(p.a, TransitionKind::Local);
    HSM_CHECK(p.root.dispatch(0) == Result::InvalidTransition);
}

void nested_regions() {
    Probe root{Composition::Parallel}, inner{Composition::Parallel}, outer, first, second, third;
    HSM_CHECK(root.add_child(inner) && root.add_child(outer) && inner.add_child(first) &&
              inner.add_child(second) && inner.add_child(third));
    start(root);
    first.go(first);
    second.consume();
    third.go(third);
    outer.consume();
    HSM_CHECK(root.dispatch(0) == Result::Transitioned);
    HSM_CHECK(first.effects == 1 && second.effects == 1 && third.effects == 1 &&
              outer.effects == 1);
    leaves(root, {&first, &second, &third, &outer});
    HSM_CHECK(!root.calls && !inner.calls && root.stop());
}

void paused_camera_with_storage() {
    Log log;
    Probe camera{1, log}, off{2, log}, live{3, log, Composition::Parallel}, capture{4, log},
        preview{5, log}, session{6, log}, recording{7, log}, paused{8, log}, storage{9, log},
        missing{10, log}, ready{11, log};
    link(camera, off, live);
    HSM_CHECK(live.add_child(capture) && live.add_child(storage));
    link(capture, preview, session);
    link(session, recording, paused);
    link(storage, missing, ready);
    start(camera);
    off.go(live);
    HSM_CHECK(camera.dispatch(0) == Result::Transitioned);
    preview.go(session);
    missing.go(ready);
    HSM_CHECK(camera.dispatch(1) == Result::Transitioned);
    recording.go(paused);
    HSM_CHECK(camera.dispatch(2) == Result::Transitioned);
    leaves(camera, {&paused, &ready});
    live.go(off);
    HSM_CHECK(camera.dispatch(3) == Result::Transitioned);
    off.go(live, TransitionKind::External, HistoryEntry::Deep);
    HSM_CHECK(camera.dispatch(4) == Result::Transitioned);
    leaves(camera, {&paused, &ready});
    session.go(preview);
    log.clear();
    HSM_CHECK(camera.dispatch(5) == Result::Transitioned && log.matches({-8, -6, 106, 5}));
    leaves(camera, {&preview, &ready});
    HSM_CHECK(camera.stop());
}

void guards_read_previous_configuration() {
    struct Guard final : Node {
        const Node* peer = nullptr;
        Node next;
        Reaction handle(const int&) const noexcept override {
            return peer->is_active() ? Reaction::go(next) : Reaction::unhandled();
        }
    } a, b;
    a.peer = &b;
    b.peer = &a;
    Node live{Composition::Parallel}, left, right;
    HSM_CHECK(live.add_child(left) && live.add_child(right));
    link(left, a, a.next);
    link(right, b, b.next);
    start(live);
    HSM_CHECK(live.dispatch(0) == Result::Transitioned);
    leaves(live, {&a.next, &b.next});
    HSM_CHECK(live.stop());
}

void shutdown_snapshot_and_restart() {
    Pair p;
    p.a.go(p.b);
    p.c.go(p.d);
    HSM_CHECK(p.root.dispatch(0) == Result::Transitioned);
    p.b.observe = &p.d;
    p.d.observe = &p.b;
    p.log.clear();
    HSM_CHECK(p.root.stop() && p.log.matches({-7, -5, -4, -2, -1}));
    HSM_CHECK(p.b.visible && p.d.visible && !p.root.is_active());
    leaves(p.root, {});
    p.b.visible = p.d.visible = false;
    p.log.clear();
    HSM_CHECK(p.root.start(HistoryEntry::Deep) && p.log.matches({1, 2, 4, 5, 7}));
    HSM_CHECK(p.b.visible && p.d.visible);
}

} // namespace

int main(int argc, char** argv) {
    return hsm_test::run(
        argc, argv,
        {HSM_TEST_CASE(shutdown_snapshot_and_restart), HSM_TEST_CASE(snapshot_and_order),
         HSM_TEST_CASE(mixed_reactions_and_fallback), HSM_TEST_CASE(conflicting_exit_is_atomic),
         HSM_TEST_CASE(invalid_peer_cancels_step), HSM_TEST_CASE(nested_regions),
         HSM_TEST_CASE(paused_camera_with_storage),
         HSM_TEST_CASE(guards_read_previous_configuration)});
}
