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
// @tparam Id Enum type whose consecutive values identify the registered states.
// @tparam Event Event type dispatched to the active state.
// @tparam N Number of states and registry entries; must be greater than zero.
template<class Id, class Event, std::size_t N>
class FlatMachine {
    static_assert(std::is_enum_v<Id> && N > 0, "Register at least one enum state ID");

public:
    using Registry = std::array<std::reference_wrapper<State<Id, Event>>, N>;

    // Supply one state per enum index. Each state must outlive the machine.
    explicit FlatMachine(Registry states) noexcept : _states(states) {}

    FlatMachine(const FlatMachine&) = delete;
    FlatMachine(FlatMachine&&) = delete;
    FlatMachine& operator=(const FlatMachine&) = delete;
    FlatMachine& operator=(FlatMachine&&) = delete;
    ~FlatMachine() = default;

    // Enter the application-selected initial state.
    bool start(Id initial) noexcept {
        if (_current || _busy || !valid_id(initial)) {
            return false;
        }
        _busy = true;
        state(initial).on_entry();
        _current = initial;
        _busy = false;
        return true;
    }

    // Exit the current state and mark the machine inactive.
    bool stop() noexcept {
        if (!_current || _busy) {
            return false;
        }
        _busy = true;
        state(*_current).on_exit();
        _current.reset();
        _busy = false;
        return true;
    }

    // Publish the most recent completed current state.
    std::optional<Id> current() const noexcept { return _current; }

    // Dispatch to just the current state and apply a valid transition.
    DispatchResult dispatch(const Event& event) noexcept {
        if (!_current || _busy) {
            return DispatchResult::InactiveOrBusy;
        }
        _busy = true;
        auto& source = state(*_current);
        const auto result = apply(source, event, source.handle(event));
        _busy = false;
        return result;
    }

private:
    // Check an ID before using it as a registry index.
    static bool valid_id(Id id) noexcept { return static_cast<std::uintmax_t>(id) < N; }

    // Access a state whose ID has already been validated.
    State<Id, Event>& state(Id id) const noexcept {
        return _states[static_cast<std::size_t>(id)].get();
    }

    // Complete a flat step using exit, transition action, then entry.
    DispatchResult apply(State<Id, Event>& source, const Event& event,
                         const EventResult<Id>& reaction) noexcept {
        if (reaction.outcome == Outcome::Unhandled) {
            return DispatchResult::Unhandled;
        }
        if (reaction.outcome == Outcome::Handled) {
            return DispatchResult::Handled;
        }
        if (!reaction.target || !valid_id(*reaction.target) ||
            reaction.kind != TransitionKind::External || reaction.entry != HistoryEntry::Initial) {
            return DispatchResult::InvalidTransition;
        }
        const Id target = *reaction.target;
        source.on_exit();
        source.on_transition(event, target);
        state(target).on_entry();
        _current = target;
        return DispatchResult::Transitioned;
    }

    const Registry _states;
    std::optional<Id> _current;
    bool _busy = false;
};

} // namespace hsm::objects
