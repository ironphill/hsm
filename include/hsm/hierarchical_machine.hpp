// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/history.hpp"
#include "hsm/state.hpp"
#include "hsm/topology.hpp"

#include <array>
#include <cstddef>
#include <optional>

namespace hsm::objects {

// Runs an exclusive state hierarchy with one active leaf. It passes unhandled
// events up the parent chain and executes transitions across that hierarchy.
template<class Id, class Event, std::size_t N>
class HierarchicalMachine {
public:
    using Registry = std::array<State<Id, Event>*, N>;

    // Use ordinary entry with a validated model and no history storage.
    HierarchicalMachine(const Topology<Id, N>& model, Registry states) noexcept
        : _model(model), _states(states) {}

    // Reuse the history helper's model so the two tables cannot disagree.
    HierarchicalMachine(History<Id, N>& history, Registry states) noexcept
        : HierarchicalMachine(history.topology(), states) {
        _history = &history;
    }

    HierarchicalMachine(const Topology<Id, N>&&, Registry) = delete;

    HierarchicalMachine(const HierarchicalMachine&) = delete;
    HierarchicalMachine(HierarchicalMachine&&) = delete;
    HierarchicalMachine& operator=(const HierarchicalMachine&) = delete;
    HierarchicalMachine& operator=(HierarchicalMachine&&) = delete;
    ~HierarchicalMachine() = default;

    // Enter the root and its initial descendants.
    bool start() noexcept {
        const auto root = _model.root();
        if (!root || _leaf || _busy) {
            return false;
        }
        for (auto* state : _states) {
            if (!state) {
                return false;
            }
        }
        _busy = true;
        enter_path(*_model.initial_leaf(*root), std::nullopt);
        _busy = false;
        return true;
    }

    // Save the outgoing history, exit the active path, and deactivate.
    bool stop() noexcept {
        if (!_leaf || _busy) {
            return false;
        }
        if (_history && !_history->record_exits(*_leaf)) {
            return false;
        }
        _busy = true;
        exit_path(std::nullopt);
        _leaf.reset();
        _busy = false;
        return true;
    }

    // Publish the leaf from the most recently completed step.
    std::optional<Id> active_leaf() const noexcept { return _leaf; }

    // Offer an event to the leaf and then to its ancestors.
    DispatchResult dispatch(const Event& event) noexcept {
        if (!_leaf || _busy) {
            return DispatchResult::InactiveOrBusy;
        }
        _busy = true;
        const auto result = dispatch_path(event);
        _busy = false;
        return result;
    }

private:
    // Access a state whose ID has already been checked against the model.
    State<Id, Event>& state(Id id) const noexcept { return *_states[static_cast<std::size_t>(id)]; }

    // Walk upward until a state consumes the event or requests a change.
    DispatchResult dispatch_path(const Event& event) noexcept {
        for (auto source = _leaf; source; source = _model.parent(*source)) {
            const auto reaction = state(*source).handle(event);
            switch (reaction.outcome) {
            case Outcome::Unhandled:
                break;
            case Outcome::Handled:
                return DispatchResult::Handled;
            case Outcome::Transition:
                return transition(*source, event, reaction);
            }
        }
        return DispatchResult::Unhandled;
    }

    // Validate a request and execute the selected transition in three phases.
    DispatchResult transition(Id source, const Event& event,
                              const EventResult<Id>& reaction) noexcept {
        if (!reaction.target || !_model.contains(*reaction.target)) {
            return DispatchResult::InvalidTransition;
        }
        const Id target = *reaction.target;
        if (reaction.entry != HistoryEntry::Initial &&
            (!_history || !_model.initial_child(target))) {
            return DispatchResult::InvalidTransition;
        }

        auto boundary = _model.external_boundary(source, target);
        if (reaction.kind == TransitionKind::Local) {
            if (source == target || !_model.within(target, source)) {
                return DispatchResult::InvalidTransition;
            }
            boundary = source;
        }

        const auto next = resolve_entry(target, boundary, reaction.entry);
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
                                    HistoryEntry entry) noexcept {
        if (_history && !_history->record_exits(*_leaf, boundary)) {
            return std::nullopt;
        }
        return entry == HistoryEntry::Initial ? _model.initial_leaf(target)
                                              : _history->resolve(target, entry);
    }

    // Exit descendants from the old leaf up to the retained boundary.
    void exit_path(std::optional<Id> boundary) noexcept {
        for (auto id = _leaf; id != boundary; id = _model.parent(*id)) {
            state(*id).on_exit();
        }
    }

    // Enter descendants from the boundary down to the resolved leaf.
    void enter_path(Id next, std::optional<Id> boundary) noexcept {
        std::array<Id, N> path;
        std::size_t count = 0;
        for (std::optional<Id> id = next; id != boundary; id = _model.parent(*id)) {
            path[count++] = *id;
        }
        while (count != 0) {
            state(path[--count]).on_entry();
        }
        _leaf = next;
    }

    const Topology<Id, N>& _model;
    const Registry _states;
    History<Id, N>* _history = nullptr;
    std::optional<Id> _leaf;
    bool _busy = false;
};

} // namespace hsm::objects
