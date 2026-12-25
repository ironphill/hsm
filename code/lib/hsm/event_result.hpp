// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/history_types.hpp"

#include <optional>

namespace hsm::objects {

enum class Outcome { Unhandled, Handled, Transition };
enum class TransitionKind { External, Local };
enum class DispatchResult {
    InactiveOrBusy, Unhandled, Handled, Transitioned, InvalidTransition
};

// Reports whether a state ignored or consumed an event, or requested a transition.
// A transition request carries its target, kind, and entry mode.
template<class Id>
struct EventResult {
    EventResult() = default;
    EventResult(const EventResult&) = default;
    EventResult(EventResult&&) = default;
    EventResult& operator=(const EventResult&) = default;
    EventResult& operator=(EventResult&&) = default;
    ~EventResult() = default;

    Outcome outcome = Outcome::Unhandled;
    std::optional<Id> target;
    TransitionKind kind = TransitionKind::External;
    HistoryEntry entry = HistoryEntry::Initial;

    // Leave an event unhandled.
    static EventResult unhandled() noexcept
    {
        return {};
    }

    // Consume an event without a state change.
    static EventResult handled() noexcept
    {
        return {Outcome::Handled, std::nullopt};
    }

    // Request a transition, including how a composite target is entered.
    static EventResult go(Id destination, TransitionKind kind = TransitionKind::External,
                          HistoryEntry entry = HistoryEntry::Initial) noexcept
    {
        return {Outcome::Transition, destination, kind, entry};
    }
};

} // namespace hsm::objects
