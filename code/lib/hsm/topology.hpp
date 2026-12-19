// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>

namespace hsm {

template<class Id>
struct TopologyNode {
    TopologyNode() = default;
    TopologyNode(const TopologyNode&) = default;
    TopologyNode(TopologyNode&&) = default;
    TopologyNode& operator=(const TopologyNode&) = default;
    TopologyNode& operator=(TopologyNode&&) = default;
    ~TopologyNode() = default;

    std::optional<Id> parent;
    std::optional<Id> initial_child;
};

// An immutable exclusive tree indexed by dense enum values.
template<class Id, std::size_t N>
class Topology {
    static_assert(std::is_enum_v<Id>, "Use enum state identifiers");
    static_assert(N > 0, "A topology needs a root");
    static_assert(N - 1 <= static_cast<std::uintmax_t>(std::numeric_limits<std::underlying_type_t<Id>>::max()),
                  "The ID type must represent every node index");

public:
    using Nodes = std::array<TopologyNode<Id>, N>;

    // Copy and validate the parent and default-child links.
    explicit Topology(Nodes nodes) noexcept : nodes_(nodes), valid_(validate()) {}

    Topology(const Topology&) = default;
    Topology(Topology&&) = default;
    Topology& operator=(const Topology&) = delete;
    Topology& operator=(Topology&&) = delete;
    ~Topology() = default;

    // Report whether all nodes belong to a single valid tree.
    bool valid() const noexcept { return valid_; }

    // Test whether an enum value indexes a node.
    static bool contains(Id state) noexcept
    {
        return static_cast<std::uintmax_t>(state) < N;
    }

    // Return the parent of a node. The root has no parent.
    std::optional<Id> parent(Id state) const noexcept
    {
        if (!valid_ || !contains(state)) {
            return std::nullopt;
        }
        return nodes_[static_cast<std::size_t>(state)].parent;
    }

    // Return the default child. A leaf has no child.
    std::optional<Id> initial_child(Id state) const noexcept
    {
        if (!valid_ || !contains(state)) {
            return std::nullopt;
        }
        return nodes_[static_cast<std::size_t>(state)].initial_child;
    }

    // Find the unique top-level state.
    std::optional<Id> root() const noexcept
    {
        if (valid_) {
            for (std::size_t i = 0; i < N; ++i) {
                if (!nodes_[i].parent) {
                    return static_cast<Id>(i);
                }
            }
        }
        return std::nullopt;
    }

    // Test ancestry, allowing a state to be within itself.
    bool within(Id state, Id owner) const noexcept
    {
        if (!valid_ || !contains(state) || !contains(owner)) {
            return false;
        }
        for (std::optional<Id> current = state; current; current = parent(*current)) {
            if (*current == owner) {
                return true;
            }
        }
        return false;
    }

    // Descend from a declared target along ordinary initial links.
    std::optional<Id> initial_leaf(Id state) const noexcept
    {
        if (!valid_ || !contains(state)) {
            return std::nullopt;
        }
        while (const auto child = initial_child(state)) {
            state = *child;
        }
        return state;
    }

    // Find the deepest common proper ancestor for an external transition.
    std::optional<Id> external_boundary(Id source, Id target) const noexcept
    {
        auto left = parent(source);
        auto right = parent(target);
        auto left_depth = depth(left);
        auto right_depth = depth(right);
        while (left_depth > right_depth) {
            left = parent(*left);
            --left_depth;
        }
        while (right_depth > left_depth) {
            right = parent(*right);
            --right_depth;
        }
        while (left != right) {
            left = parent(*left);
            right = parent(*right);
        }
        return left;
    }

private:
    // Count a state and its ancestors. An absent state has depth zero.
    std::size_t depth(std::optional<Id> state) const noexcept
    {
        std::size_t count = 0;
        for (; state; state = parent(*state)) {
            ++count;
        }
        return count;
    }

    // Check links and defaults, then ensure each parent chain terminates.
    bool validate() const noexcept
    {
        std::size_t roots = 0;
        for (std::size_t i = 0; i < N; ++i) {
            const auto& node = nodes_[i];
            if (node.parent) {
                if (!contains(*node.parent) ||
                    !nodes_[static_cast<std::size_t>(*node.parent)].initial_child) {
                    return false;
                }
            } else {
                ++roots;
            }
            if (node.initial_child &&
                (!contains(*node.initial_child) ||
                 nodes_[static_cast<std::size_t>(*node.initial_child)].parent !=
                     static_cast<Id>(i))) {
                return false;
            }
        }
        if (roots != 1) {
            return false;
        }
        for (const auto& node : nodes_) {
            auto ancestor = node.parent;
            std::size_t hops = 0;
            while (ancestor) {
                if (++hops >= N) {
                    return false;
                }
                ancestor = nodes_[static_cast<std::size_t>(*ancestor)].parent;
            }
        }
        return true;
    }

    const Nodes nodes_;
    const bool valid_;
};

template<class Id, std::size_t N>
Topology(std::array<TopologyNode<Id>, N>) -> Topology<Id, N>;

} // namespace hsm

