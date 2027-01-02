// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "clip_model.hpp"
#include "hsm/tree/state.hpp"
#include <iostream>

namespace clip {
using namespace examples::camera_clip;
using Node = hsm::tree::State<E>;

// Bind each rule to its target once during construction. Only object references are
// needed during selection. Effects run after all exit actions have finished.
class ClipState final : public Node {
public:
    void configure(S id, const std::array<ClipState, state_count>& states) {
        _id = id;
        for (const auto& rule : rules) {
            if (rule.source == id)
                _rules.push_back(
                    {rule.event,
                     rule.target ? &states[static_cast<std::size_t>(*rule.target)] : nullptr,
                     rule.action});
        }
    }

private:
    struct Binding {
        E event;
        const Node* target;
        std::string_view action;
    };
    S _id = S::Recorder;
    std::vector<Binding> _rules;
    Reaction handle(const E& event) const noexcept override {
        for (const auto& binding : _rules)
            if (binding.event == event)
                return binding.target ? Reaction::go(*binding.target) : Reaction::handled();
        return Reaction::unhandled();
    }
    static void perform(std::string_view action) noexcept {
        if (!action.empty())
            std::cout << action << '\n';
    }
    void on_entry() noexcept override {
        perform(state_actions[static_cast<std::size_t>(_id)].entry);
    }
    void on_exit() noexcept override { perform(state_actions[static_cast<std::size_t>(_id)].exit); }
    void on_handled(const E& event) noexcept override {
        for (const auto& binding : _rules)
            if (binding.event == event) {
                perform(binding.action);
                return;
            }
    }
    void on_transition(const E& event, const Node&) noexcept override { on_handled(event); }
};
} // namespace clip
