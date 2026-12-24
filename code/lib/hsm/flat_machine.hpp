// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/state.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <type_traits>

namespace hsm::objects {

// Runs a flat state machine with one active state at a time. It dispatches
// events and runs transition and lifecycle callbacks on application-owned states.
template<class Id, class Event, std::size_t N>
class FlatMachine {
    static_assert(std::is_enum_v<Id> && N > 0, "Register at least one enum state ID");

public:
    using Registry = std::array<std::reference_wrapper<State<Id, Event>>, N>;

    // Supply one state per enum index. Each state must outlive the machine.
    explicit FlatMachine(Registry states) noexcept : states_(states) {}

    FlatMachine(const FlatMachine&) = delete;
    FlatMachine(FlatMachine&&) = delete;
    FlatMachine& operator=(const FlatMachine&) = delete;
    FlatMachine& operator=(FlatMachine&&) = delete;
    ~FlatMachine() = default;

    // Enter the application-selected initial state.
    bool start(Id initial) noexcept
    {
        if (current_ || busy_ || !valid_id(initial)) {
            return false;
        }
        busy_ = true;
        state(initial).on_entry();
        current_ = initial;
        busy_ = false;
        return true;
    }

    // Exit the current state and mark the machine inactive.
    bool stop() noexcept
    {
        if (!current_ || busy_) {
            return false;
        }
        busy_ = true;
        state(*current_).on_exit();
        current_.reset();
        busy_ = false;
        return true;
    }

    // Publish the most recent completed current state.
    std::optional<Id> current() const noexcept { return current_; }

    // Dispatch to just the current state and apply a valid transition.
    DispatchResult dispatch(const Event& event) noexcept
    {
        if (!current_ || busy_) {
            return DispatchResult::InactiveOrBusy;
        }
        busy_ = true;
        auto& source = state(*current_);
        const auto result = apply(source, event, source.handle(event));
        busy_ = false;
        return result;
    }

private:
    // Check an ID before using it as a registry index.
    static bool valid_id(Id id) noexcept
    {
        return static_cast<std::uintmax_t>(id) < N;
    }

    // Access a state whose ID has already been validated.
    State<Id, Event>& state(Id id) const noexcept
    {
        return states_[static_cast<std::size_t>(id)].get();
    }

    // Complete a flat step using exit, transition action, then entry.
    DispatchResult apply(State<Id, Event>& source, const Event& event,
                         const EventResult<Id>& reply) noexcept
    {
        if (reply.outcome == Outcome::Unhandled) {
            return DispatchResult::Unhandled;
        }
        if (reply.outcome == Outcome::Handled) {
            return DispatchResult::Handled;
        }
        if (!reply.target || !valid_id(*reply.target) ||
            reply.kind != TransitionKind::External ||
            reply.entry != HistoryEntry::Initial) {
            return DispatchResult::InvalidTransition;
        }
        const Id target = *reply.target;
        source.on_exit();
        source.on_transition(event, target);
        state(target).on_entry();
        current_ = target;
        return DispatchResult::Transitioned;
    }

    const Registry states_;
    std::optional<Id> current_;
    bool busy_ = false;
};

} // namespace hsm::objects
