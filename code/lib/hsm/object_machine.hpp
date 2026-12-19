// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/history.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <type_traits>

namespace hsm::objects {

enum class Outcome { Unhandled, Handled, Transition };
enum class TransitionKind { External, Local };
enum class DispatchResult {
    InactiveOrBusy, Unhandled, Handled, Transitioned, InvalidTransition
};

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

template<class Id, class Event, std::size_t N>
class FlatMachine {
    static_assert(std::is_enum_v<Id> && N > 0, "Register at least one enum state ID");

public:
    using Registry = std::array<State<Id, Event>*, N>;

    // Copy the registry of application-owned state objects.
    explicit FlatMachine(Registry states) noexcept : states_(states) {}

    FlatMachine(const FlatMachine&) = delete;
    FlatMachine(FlatMachine&&) = delete;
    FlatMachine& operator=(const FlatMachine&) = delete;
    FlatMachine& operator=(FlatMachine&&) = delete;
    ~FlatMachine() = default;

    // Enter the application-selected initial state.
    bool start(Id initial) noexcept
    {
        auto* state = lookup(initial);
        if (!state || current_ || busy_) {
            return false;
        }
        busy_ = true;
        state->on_entry();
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
        lookup(*current_)->on_exit();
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
        auto& source = *lookup(*current_);
        const auto result = apply(source, event, source.handle(event));
        busy_ = false;
        return result;
    }

private:
    // Look up a registered state without dereferencing an invalid ID.
    State<Id, Event>* lookup(Id id) const noexcept
    {
        const auto index = static_cast<std::uintmax_t>(id);
        return index < N ? states_[static_cast<std::size_t>(index)] : nullptr;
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
        auto* target = reply.target ? lookup(*reply.target) : nullptr;
        if (!target || reply.kind != TransitionKind::External ||
            reply.entry != HistoryEntry::Initial) {
            return DispatchResult::InvalidTransition;
        }
        source.on_exit();
        source.on_transition(event, *reply.target);
        target->on_entry();
        current_ = *reply.target;
        return DispatchResult::Transitioned;
    }

    const Registry states_;
    std::optional<Id> current_;
    bool busy_ = false;
};

template<class Id, class Event, std::size_t N>
class HierarchicalMachine {
public:
    using Registry = std::array<State<Id, Event>*, N>;

    // Use ordinary entry with a validated model and no history storage.
    HierarchicalMachine(const Topology<Id, N>& model, Registry states) noexcept
        : model_(model), states_(states)
    {
    }

    // Reuse the history helper's model so the two tables cannot disagree.
    HierarchicalMachine(History<Id, N>& history, Registry states) noexcept
        : HierarchicalMachine(history.topology(), states)
    {
        history_ = &history;
    }

    HierarchicalMachine(const Topology<Id, N>&&, Registry) = delete;

    HierarchicalMachine(const HierarchicalMachine&) = delete;
    HierarchicalMachine(HierarchicalMachine&&) = delete;
    HierarchicalMachine& operator=(const HierarchicalMachine&) = delete;
    HierarchicalMachine& operator=(HierarchicalMachine&&) = delete;
    ~HierarchicalMachine() = default;

    // Enter the root and its initial descendants.
    bool start() noexcept
    {
        const auto root = model_.root();
        if (!root || leaf_ || busy_) {
            return false;
        }
        for (auto* state : states_) {
            if (!state) {
                return false;
            }
        }
        busy_ = true;
        enter_path(*model_.initial_leaf(*root), std::nullopt);
        busy_ = false;
        return true;
    }

    // Save the outgoing history, exit the active path, and deactivate.
    bool stop() noexcept
    {
        if (!leaf_ || busy_) {
            return false;
        }
        if (history_ && !history_->record_exits(*leaf_)) {
            return false;
        }
        busy_ = true;
        exit_path(std::nullopt);
        leaf_.reset();
        busy_ = false;
        return true;
    }

    // Publish the leaf from the most recently completed step.
    std::optional<Id> active_leaf() const noexcept { return leaf_; }

    // Offer an event to the leaf and then to its ancestors.
    DispatchResult dispatch(const Event& event) noexcept
    {
        if (!leaf_ || busy_) {
            return DispatchResult::InactiveOrBusy;
        }
        busy_ = true;
        const auto result = dispatch_path(event);
        busy_ = false;
        return result;
    }

private:
    // Access a state whose ID has already been checked against the model.
    State<Id, Event>& state(Id id) const noexcept
    {
        return *states_[static_cast<std::size_t>(id)];
    }

    // Walk upward until a state consumes the event or requests a change.
    DispatchResult dispatch_path(const Event& event) noexcept
    {
        for (auto source = leaf_; source; source = model_.parent(*source)) {
            const auto reply = state(*source).handle(event);
            switch (reply.outcome) {
            case Outcome::Unhandled:
                break;
            case Outcome::Handled:
                return DispatchResult::Handled;
            case Outcome::Transition:
                return transition(*source, event, reply);
            }
        }
        return DispatchResult::Unhandled;
    }

    // Validate a request and execute the selected transition in three phases.
    DispatchResult transition(Id source, const Event& event,
                              const EventResult<Id>& reply) noexcept
    {
        if (!reply.target || !model_.contains(*reply.target)) {
            return DispatchResult::InvalidTransition;
        }
        const Id target = *reply.target;
        if (reply.entry != HistoryEntry::Initial &&
            (!history_ || !model_.initial_child(target))) {
            return DispatchResult::InvalidTransition;
        }

        auto boundary = model_.external_boundary(source, target);
        if (reply.kind == TransitionKind::Local) {
            if (source == target || !model_.within(target, source)) {
                return DispatchResult::InvalidTransition;
            }
            boundary = source;
        }

        const auto next = resolve_entry(target, boundary, reply.entry);
        if (!next) {
            return DispatchResult::InvalidTransition;
        }

        exit_path(boundary);
        state(source).on_transition(event, target);
        enter_path(*next, boundary);
        return DispatchResult::Transitioned;
    }

    // Remember exited composites, then choose the actual destination leaf.
    std::optional<Id> resolve_entry(Id target, std::optional<Id> boundary,
                                    HistoryEntry entry) noexcept
    {
        if (history_ && !history_->record_exits(*leaf_, boundary)) {
            return std::nullopt;
        }
        return entry == HistoryEntry::Initial
            ? model_.initial_leaf(target)
            : history_->resolve(target, entry);
    }

    // Exit descendants from the old leaf up to the retained boundary.
    void exit_path(std::optional<Id> boundary) noexcept
    {
        for (auto id = leaf_; id != boundary; id = model_.parent(*id)) {
            state(*id).on_exit();
        }
    }

    // Enter descendants from the boundary down to the resolved leaf.
    void enter_path(Id next, std::optional<Id> boundary) noexcept
    {
        std::array<Id, N> path;
        std::size_t count = 0;
        for (std::optional<Id> id = next; id != boundary; id = model_.parent(*id)) {
            path[count++] = *id;
        }
        while (count != 0) {
            state(path[--count]).on_entry();
        }
        leaf_ = next;
    }

    const Topology<Id, N>& model_;
    const Registry states_;
    History<Id, N>* history_ = nullptr;
    std::optional<Id> leaf_;
    bool busy_ = false;
};

} // namespace hsm::objects

