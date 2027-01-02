// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "tree_probe.hpp"

namespace {
using namespace tree_test;
void parent_exit() {
    Log log;
    Probe root{1, log}, clip{2, log}, recording{3, log}, paused{4, log}, preview{5, log};
    link(root, clip, preview);
    link(clip, recording, paused);
    start(root);
    recording.go(paused);
    log.clear();
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && log.matches({-3, 103, 4}));
    clip.go(preview);
    log.clear();
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && log.matches({-4, -2, 102, 5}));
    HSM_CHECK(clip.declared == &preview && root.active_child() == &preview && !clip.active_child());
    preview.go(clip);
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && preview.declared == &clip &&
              recording.is_active());
    HSM_CHECK(root.stop());
}

void local_and_external() {
    Log log;
    Probe root{1, log}, a{2, log}, b{3, log}, nested{4, log}, x{5, log}, y{6, log};
    link(root, a, b);
    link(a, nested, x);
    HSM_CHECK(nested.add_child(y) && nested.set_initial(y));
    start(root);
    a.go(x, TransitionKind::Local);
    log.clear();
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && log.matches({-6, -4, 102, 5}));
    a.go(nested);
    log.clear();
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && log.matches({-5, -2, 102, 2, 4, 6}));
    a.go(b, TransitionKind::Local);
    HSM_CHECK(root.dispatch(0) == Result::InvalidTransition && y.is_active());
    a.decline();
    root.go(b);
    log.clear();
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && log.matches({-6, -4, -2, -1, 101, 1, 3}));
    HSM_CHECK(root.stop());
}

void nested_target_from_outside() {
    Probe root, off, live{Composition::Parallel}, capture, storage, preview, recording, ready,
        missing;
    link(root, off, live);
    HSM_CHECK(live.add_child(capture) && live.add_child(storage));
    link(capture, preview, recording);
    link(storage, missing, ready);
    start(root);
    off.go(recording);
    HSM_CHECK(root.dispatch(1) == Result::Transitioned);
    leaves(root, {&recording, &missing});
    live.go(off);
    HSM_CHECK(root.dispatch(2) == Result::Transitioned && !storage.is_active() &&
              !capture.is_active());
    leaves(root, {&off});
    HSM_CHECK(root.stop());
}

void external_target_is_ancestor() {
    Log log;
    Probe root{1, log}, on{2, log}, off{3, log}, first{4, log}, second{5, log};
    link(root, on, off);
    link(on, first, second);
    start(root);
    first.go(second);
    HSM_CHECK(root.dispatch(0) == Result::Transitioned);
    log.clear();
    second.go(on);
    HSM_CHECK(root.dispatch(1) == Result::Transitioned && log.matches({-5, -2, 105, 2, 4}));
    HSM_CHECK(root.active_child() == &on && on.active_child() == &first);
    HSM_CHECK(root.stop());
}

void local_target_inside_parallel() {
    Probe root, idle, live{Composition::Parallel}, capture, storage, preview, recording, ready,
        missing;
    link(root, idle, live);
    HSM_CHECK(live.add_child(capture) && live.add_child(storage));
    link(capture, preview, recording);
    link(storage, missing, ready);
    start(root);
    root.go(ready, TransitionKind::Local);
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && root.active_child() == &live);
    leaves(live, {&preview, &ready});
    root.go(recording, TransitionKind::Local);
    HSM_CHECK(root.dispatch(1) == Result::Transitioned);
    leaves(capture, {&recording});
    leaves(storage, {&missing});
    HSM_CHECK(root.stop());
}

} // namespace

int main(int argc, char** argv) {
    return hsm_test::run(argc, argv,
                         {HSM_TEST_CASE(external_target_is_ancestor),
                          HSM_TEST_CASE(local_target_inside_parallel), HSM_TEST_CASE(parent_exit),
                          HSM_TEST_CASE(local_and_external),
                          HSM_TEST_CASE(nested_target_from_outside)});
}
