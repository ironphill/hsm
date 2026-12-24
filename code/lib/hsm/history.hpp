// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/history_types.hpp"
#include "hsm/topology.hpp"

#include <array>
#include <cstddef>
#include <optional>

namespace hsm {

template<class State>
using HistoryNode = TopologyNode<State>;

// Remembers the last active child of each exited composite so shallow or deep
// history entry can restore a previously active configuration.
template<class State, std::size_t N>
class History {
public:
    // Store an immutable copy of the exclusive hierarchy.
    explicit History(std::array<HistoryNode<State>, N> nodes) noexcept : topology_(nodes)
    {
    }

    History(const History&) = default;
    History(History&&) = default;
    History& operator=(const History&) = delete;
    History& operator=(History&&) = delete;
    ~History() = default;

    // Report malformed roots, parents, initial children, or cycles.
    bool valid() const noexcept { return topology_.valid(); }

    // Share this instance's topology with its hierarchical dispatcher.
    const Topology<State, N>& topology() const noexcept { return topology_; }

    // Record only composites that actually exit. A null boundary exits all.
    bool record_exits(State leaf, std::optional<State> boundary = {}) noexcept
    {
        if (!valid() || !topology_.contains(leaf) || topology_.initial_child(leaf) ||
            (boundary && !topology_.within(leaf, *boundary))) {
            return false;
        }
        for (State child = leaf; child != boundary;) {
            const auto parent = topology_.parent(child);
            if (!parent || parent == boundary) {
                break;
            }
            remembered_[index(*parent)] = child;
            child = *parent;
        }
        return true;
    }

    // Resolve ordinary, shallow, or deep entry to one concrete leaf.
    std::optional<State> resolve(
        State owner, HistoryEntry entry, std::optional<State> fallback = {}) const noexcept
    {
        if (!valid() || !topology_.contains(owner) ||
            (fallback && (*fallback == owner || !topology_.within(*fallback, owner)))) {
            return std::nullopt;
        }
        State state = owner;
        if (entry != HistoryEntry::Initial) {
            const auto child = remembered_[index(owner)];
            if (!child) {
                return topology_.initial_leaf(fallback.value_or(owner));
            }
            state = *child;
            if (entry == HistoryEntry::Deep) {
                while (remembered_[index(state)]) {
                    state = *remembered_[index(state)];
                }
            }
        }
        return topology_.initial_leaf(state);
    }

    // Clear one history slot, or every slot beneath its owner.
    bool clear(State owner, HistoryScope scope = HistoryScope::ThisState) noexcept
    {
        if (!valid() || !topology_.contains(owner)) {
            return false;
        }
        remembered_[index(owner)].reset();
        if (scope == HistoryScope::Subtree) {
            for (std::size_t i = 0; i < N; ++i) {
                if (topology_.within(static_cast<State>(i), owner)) {
                    remembered_[i].reset();
                }
            }
        }
        return true;
    }

private:
    // Convert the dense enum ID to its table index.
    static std::size_t index(State state) noexcept
    {
        return static_cast<std::size_t>(state);
    }

    const Topology<State, N> topology_;
    std::array<std::optional<State>, N> remembered_{};
};

template<class State, std::size_t N>
History(std::array<TopologyNode<State>, N>) -> History<State, N>;

} // namespace hsm
