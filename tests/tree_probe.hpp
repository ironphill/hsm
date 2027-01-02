// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/tree/state.hpp"
#include "test_support.hpp"

namespace tree_test {
using namespace hsm::tree;
using hsm::HistoryEntry;
using hsm::HistoryScope;
using Node = State<int>;
using Result = DispatchResult;
using Log = hsm_test::Trace<int>;

// Trace codes: id for entry, -id for exit, 100+id for transition, 200+id for consumption.
struct Probe final : Node {
    explicit Probe(Composition mode = Composition::Exclusive) : Node(mode) {}
    Probe(int id, Log& log, Composition mode = Composition::Exclusive)
        : Node(mode), id(id), log(&log) {}
    int id = 0;
    Log* log = nullptr;
    Reaction reaction = Reaction::unhandled();
    mutable int calls = 0;
    const Node* declared = nullptr;
    const Node* observe = nullptr;
    bool visible = false;
    int effects = 0;
    void record(int value) noexcept {
        if (log)
            log->add(value);
        if (observe)
            visible = observe->is_active();
    }
    Reaction handle(const int&) const noexcept override {
        ++calls;
        return reaction;
    }
    void on_entry() noexcept override { record(id); }
    void on_exit() noexcept override { record(-id); }
    void on_transition(const int&, const Node& target) noexcept override {
        declared = &target;
        ++effects;
        record(100 + id);
    }
    void on_handled(const int&) noexcept override {
        ++effects;
        record(200 + id);
    }
    void go(const Node& target, TransitionKind kind = TransitionKind::External,
            HistoryEntry entry = HistoryEntry::Initial) {
        reaction = Reaction::go(target, kind, entry);
    }
    void consume() { reaction = Reaction::handled(); }
    void decline() { reaction = Reaction::unhandled(); }
};

inline void link(Node& parent, Node& initial, Node& other) {
    HSM_CHECK(parent.add_child(initial) && parent.add_child(other) && parent.set_initial(initial));
}
inline void start(Node& root) {
    HSM_CHECK(root.prepare() && root.start());
}

inline void leaves(const Node& root, std::initializer_list<const Node*> expected) {
    auto it = expected.begin();
    root.for_each_active_leaf([&](const Node& n) {
        HSM_CHECK(it != expected.end() && *it++ == &n);
        for (auto* p = &n; p; p = p->parent())
            HSM_CHECK(p->is_active());
    });
    HSM_CHECK(it == expected.end());
}

struct Pair {
    Log log;
    Probe root{1, log, Composition::Parallel}, left{2, log}, a{3, log}, b{4, log}, right{5, log},
        c{6, log}, d{7, log};
    explicit Pair(bool reverse = false) {
        HSM_CHECK(root.add_child(reverse ? right : left) && root.add_child(reverse ? left : right));
        link(left, a, b);
        link(right, c, d);
        start(root);
    }
    ~Pair() {
        if (root.is_active())
            HSM_CHECK(root.stop());
    }
};
} // namespace tree_test
