// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "tree_probe.hpp"

namespace {
using namespace tree_test;
void self_and_targetless() {
    Log log;
    Probe root{1, log}, a{2, log}, b{3, log};
    link(root, a, b);
    start(root);
    HSM_CHECK(log.matches({1, 2}));
    log.clear();
    a.consume();
    HSM_CHECK(root.dispatch(1) == Result::Handled && log.matches({202}) && !root.calls);
    a.go(a);
    HSM_CHECK(root.dispatch(2) == Result::Transitioned && log.matches({202, -2, 102, 2}));
    a.go(b);
    HSM_CHECK(root.dispatch(3) == Result::Transitioned && root.active_child() == &b);
    HSM_CHECK(root.stop() && log.matches({202, -2, 102, 2, -2, 102, 3, -3, -1}));
}

void reject_invalid_targets() {
    Probe root, a, b, foreign;
    link(root, a, b);
    start(root);
    start(foreign);
    a.go(foreign);
    HSM_CHECK(root.dispatch(0) == Result::InvalidTransition);
    a.go(b, TransitionKind::Local);
    HSM_CHECK(root.dispatch(0) == Result::InvalidTransition);
    a.go(b, TransitionKind::External, HistoryEntry::Deep);
    HSM_CHECK(root.dispatch(0) == Result::InvalidTransition && a.is_active() && !a.effects);
    HSM_CHECK(root.stop() && foreign.stop());
}

void busy_during_callbacks() {
    struct Reentrant final : Node {
        mutable int checks = 0;
        void check() noexcept {
            ++checks;
            HSM_CHECK(!start() && !stop() && !clear_history() &&
                      dispatch(0) == Result::InactiveOrBusy);
        }
        void on_entry() noexcept override { check(); }
        void on_exit() noexcept override { check(); }
        Reaction handle(const int&) const noexcept override {
            const_cast<Reentrant*>(this)->check();
            return Reaction::go(*this);
        }
        void on_transition(const int&, const Node&) noexcept override { check(); }
    } root;
    start(root);
    HSM_CHECK(root.dispatch(0) == Result::Transitioned && root.stop() && root.checks == 6);
}
} // namespace

int main(int argc, char** argv) {
    return hsm_test::run(argc, argv,
                         {HSM_TEST_CASE(self_and_targetless), HSM_TEST_CASE(reject_invalid_targets),
                          HSM_TEST_CASE(busy_during_callbacks)});
}
