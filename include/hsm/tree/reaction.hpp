// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/history_types.hpp"

namespace hsm::tree {

// Chooses exclusive-child or parallel-region composition.
enum class Composition {
    // Allows only one direct child to be active.
    Exclusive,
    // Allows every direct region to be active.
    Parallel
};

// Chooses the boundary rule used for a transition.
enum class TransitionKind {
    // Starts at the source's containing boundary.
    External,
    // Keeps transition activity within the source state.
    Local
};

// Reports the result of event dispatch.
enum class DispatchResult {
    // Reports that the state tree is inactive or already dispatching.
    InactiveOrBusy,
    // Reports that no active state consumed the event.
    Unhandled,
    // Reports that an active state consumed the event without transition.
    Handled,
    // Reports that dispatch completed a state transition.
    Transitioned,
    // Reports that a transition target or boundary was invalid.
    InvalidTransition,
    // Reports that simultaneous transition planning conflicted.
    Conflict
};

// Identifies a state-tree validation failure.
enum class ValidationError {
    // Reports successful validation.
    None,
    // Reports that preparation was requested on a child state.
    NotRoot,
    // Reports that preparation was requested after the tree was frozen.
    AlreadyPrepared,
    // Reports an invalid runtime link that should not occur through the public API.
    InvalidLink,
    // Reports an exclusive state with children and no initial child.
    MissingInitial,
    // Reports an unknown composition mode.
    InvalidComposition,
    // Reports a parallel state with fewer than two child regions.
    TooFewRegions
};

template<class Event>
class State;

// Describes one state reaction without immediately changing the state tree.
template<class Event>
class Reaction {
public:
    // Returns a reaction that does not consume or transition for an event.
    static Reaction unhandled() noexcept { return {}; }

    // Returns a reaction that consumes an event without transitioning.
    static Reaction handled() noexcept { return Reaction{true}; }

    // Returns a reaction that consumes an event and transitions to target.
    static Reaction go(const State<Event>& target, TransitionKind kind = TransitionKind::External,
                       HistoryEntry entry = HistoryEntry::Initial) noexcept {
        return Reaction{true, &target, kind, entry};
    }

    // Prevents constructing a transition from a temporary target state.
    static Reaction go(const State<Event>&&, TransitionKind = TransitionKind::External,
                       HistoryEntry = HistoryEntry::Initial) = delete;

private:
    friend class State<Event>;

    // Constructs an empty, unaccepted reaction.
    Reaction() = default;

    // Constructs a reaction with its acceptance and transition details.
    explicit Reaction(bool accepted, const State<Event>* target = nullptr,
                      TransitionKind kind = TransitionKind::External,
                      HistoryEntry entry = HistoryEntry::Initial) noexcept
        : _accepted(accepted), _target(target), _kind(kind), _entry(entry) {}

    // Records whether this reaction consumes the event.
    bool _accepted = false;

    // Points to the transition target, or is null for handled/unhandled reactions.
    const State<Event>* _target = nullptr;

    // Stores the transition boundary mode.
    TransitionKind _kind = TransitionKind::External;

    // Stores the history entry mode for a transition.
    HistoryEntry _entry = HistoryEntry::Initial;
};

} // namespace hsm::tree
