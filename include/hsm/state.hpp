// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/event_result.hpp"

namespace hsm::objects {

// Interface for application-defined states. The machine calls it to handle
// events and run entry, exit, and transition actions.
template<class Id, class Event>
class State {
public:
    State() = default;
    State(const State&) = default;
    State(State&&) = default;
    State& operator=(const State&) = default;
    State& operator=(State&&) = default;
    virtual ~State() = default;

    // Offer an event to this state and report its decision.
    virtual EventResult<Id> handle(const Event& event) noexcept = 0;

    // Run when the manager enters this state.
    virtual void on_entry() noexcept {}

    // Run when the manager leaves this state.
    virtual void on_exit() noexcept {}

    // Run on the declaring state between exits and entries.
    virtual void on_transition(const Event&, Id) noexcept {}
};

} // namespace hsm::objects
