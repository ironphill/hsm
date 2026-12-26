// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include <optional>

namespace hsm {

// Describes one state's place in the hierarchy through its parent and, for a
// composite state, the initial child selected on ordinary entry.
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

} // namespace hsm
