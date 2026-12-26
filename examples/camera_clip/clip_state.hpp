// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "rule.hpp"
#include "state_actions.hpp"
#include "types.hpp"

#include <string_view>

namespace examples::camera_clip {

class ClipState final : public hsm::objects::State<S, E> {
public:
    // Bind this state object to its camera rules and actions.
    explicit ClipState(S id) noexcept : _id(id) {}

    ClipState(const ClipState&) = default;
    ClipState(ClipState&&) = default;
    ClipState& operator=(const ClipState&) = default;
    ClipState& operator=(ClipState&&) = default;
    ~ClipState() override = default;

    // Select this state's rule and run its action for a targetless event.
    Reaction handle(const E& event) noexcept override;

    // Run this state's entry action when the manager enters it.
    void on_entry() noexcept override;

    // Run this state's exit action when the manager leaves it.
    void on_exit() noexcept override;

    // Apply the declaring state's rule action between exit and entry.
    void on_transition(const E& event, S) noexcept override;

private:
    // Look up the lifecycle actions for this state ID.
    const StateActions& actions() const noexcept;

    // Find the first rule for this state and event.
    const Rule* find_rule(E event) const noexcept;

    // Log the simulated hardware or file operation.
    static void perform(std::string_view action) noexcept;

    S _id;
};

} // namespace examples::camera_clip
