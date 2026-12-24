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
