// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "tree_probe.hpp"
#include <type_traits>
namespace {
using namespace tree_test;
void single_leaf() {
    static_assert(!std::is_copy_constructible_v<Node> && !std::is_move_constructible_v<Node>);
    Node root;
    HSM_CHECK(!root.is_active() && !root.parent() && !root.active_child());
    HSM_CHECK(!root.start() && !root.stop() && !root.clear_history());
    HSM_CHECK(root.dispatch(0) == Result::InactiveOrBusy);
    HSM_CHECK(root.prepare());
    HSM_CHECK(!root.start(HistoryEntry::Deep) && root.start());
    leaves(root, {&root});
    HSM_CHECK(!root.start() && root.dispatch(0) == Result::Unhandled && root.stop());
    leaves(root, {});
    HSM_CHECK(!root.stop() && root.start() && root.stop());
}

void invalid_links_and_freeze() {
    Node root, child, leaf, other;
    HSM_CHECK(!root.add_child(root) && root.add_child(child) && !root.add_child(child));
    HSM_CHECK(child.parent() == &root && !other.add_child(child) && child.add_child(leaf));
    HSM_CHECK(!leaf.add_child(root) && !root.set_initial(leaf));
    HSM_CHECK(!child.start() && !child.stop() && !child.clear_history() &&
              child.dispatch(0) == Result::InactiveOrBusy);
    HSM_CHECK(child.prepare().error == ValidationError::NotRoot);
    HSM_CHECK(root.prepare().error == ValidationError::MissingInitial);
    HSM_CHECK(root.set_initial(child));
    auto error = root.prepare();
    HSM_CHECK(error.node == &child && error.error == ValidationError::MissingInitial);
    HSM_CHECK(child.set_initial(leaf));
    start(root);
    HSM_CHECK(!child.start() && !child.stop() && child.dispatch(0) == Result::InactiveOrBusy);
    HSM_CHECK(root.stop() && !root.add_child(other) && !child.set_initial(leaf) &&
              !other.add_child(root));
    HSM_CHECK(root.prepare().error == ValidationError::AlreadyPrepared);
}

void parallel_arity() {
    Node root{Composition::Parallel}, a, b;
    HSM_CHECK(root.prepare().error == ValidationError::TooFewRegions);
    HSM_CHECK(root.add_child(a) && !root.set_initial(a) && !root.prepare() && root.add_child(b));
    start(root);
    HSM_CHECK(!root.active_child() && !a.active_child());
    leaves(root, {&a, &b});
    HSM_CHECK(root.stop());
}

void deep_and_wide() {
    constexpr int count = 2048;
    auto chain = std::make_unique<Node[]>(count);
    for (int i = count - 1; i > 0; --i) {
        HSM_CHECK(chain[i - 1].add_child(chain[i]) && chain[i - 1].set_initial(chain[i]));
    }
    start(chain[0]);
    leaves(chain[0], {&chain[count - 1]});
    HSM_CHECK(chain[0].dispatch(1) == Result::Unhandled && chain[0].stop());
    Node parallel{Composition::Parallel};
    auto children = std::make_unique<Node[]>(count);
    for (int i = 0; i < count; ++i)
        HSM_CHECK(parallel.add_child(children[i]));
    start(parallel);
    int visited = 0;
    parallel.for_each_active_leaf([&](const Node& n) { HSM_CHECK(&n == &children[visited++]); });
    HSM_CHECK(visited == count && parallel.stop());
}

void inactive_branch_must_validate() {
    Log log;
    Probe root{1, log}, idle{2, log}, session{3, log}, leaf{4, log};
    link(root, idle, session);
    HSM_CHECK(session.add_child(leaf));
    const auto result = root.prepare();
    HSM_CHECK(result.error == ValidationError::MissingInitial && result.node == &session);
    HSM_CHECK(!root.start() && log.matches({}));
    HSM_CHECK(session.set_initial(leaf));
    start(root);
    const Node& child = leaf;
    HSM_CHECK(child.parent() == &session && log.matches({1, 2}));
    leaves(session, {});
    HSM_CHECK(root.stop());
}

void invalid_options() {
    Node broken{static_cast<Composition>(99)};
    HSM_CHECK(broken.prepare().error == ValidationError::InvalidComposition);
    Probe root, a, b;
    link(root, a, b);
    HSM_CHECK(root.prepare() && !root.start(static_cast<HistoryEntry>(99)));
    HSM_CHECK(root.start() && !root.clear_history(static_cast<HistoryScope>(99)));
    a.go(b, static_cast<TransitionKind>(99));
    HSM_CHECK(root.dispatch(0) == Result::InvalidTransition);
    a.go(root, TransitionKind::External, static_cast<HistoryEntry>(99));
    HSM_CHECK(root.dispatch(0) == Result::InvalidTransition && !a.effects && a.is_active());
    HSM_CHECK(root.stop());
}

} // namespace

int main(int argc, char** argv) {
    return hsm_test::run(argc, argv,
                         {HSM_TEST_CASE(inactive_branch_must_validate),
                          HSM_TEST_CASE(invalid_options), HSM_TEST_CASE(single_leaf),
                          HSM_TEST_CASE(invalid_links_and_freeze), HSM_TEST_CASE(parallel_arity),
                          HSM_TEST_CASE(deep_and_wide)});
}
