// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "clip_state.hpp"
#include "clip_model.hpp"

#include <cstddef>
#include <iostream>

namespace examples::camera_clip {

Reaction ClipState::handle(const E& event) noexcept {
    const auto* rule = find_rule(event);
    if (!rule) {
        return {};
    }
    if (rule->target) {
        return Reaction::go(*rule->target);
    }
    perform(rule->action);
    return Reaction::handled();
}

void ClipState::on_entry() noexcept {
    perform(actions().entry);
}

void ClipState::on_exit() noexcept {
    perform(actions().exit);
}

void ClipState::on_transition(const E& event, S) noexcept {
    if (const auto* rule = find_rule(event)) {
        perform(rule->action);
    }
}

const StateActions& ClipState::actions() const noexcept {
    return state_actions[static_cast<std::size_t>(_id)];
}

const Rule* ClipState::find_rule(E event) const noexcept {
    for (const auto& rule : rules) {
        if (rule.source == _id && rule.event == event) {
            return &rule;
        }
    }
    return nullptr;
}

void ClipState::perform(std::string_view action) noexcept {
    if (!action.empty()) {
        std::cout << action << '\n';
    }
}

} // namespace examples::camera_clip
