// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/topology.hpp"

#include <cstddef>
#include <optional>

namespace hsm_test::branching {

enum class Id { Root, Online, Idle, Session, Recording, Paused, Offline, Standby, Service, Count };

inline constexpr auto state_count = static_cast<std::size_t>(Id::Count);
using Model = hsm::Topology<Id, state_count>;
using Node = hsm::TopologyNode<Id>;

inline constexpr Model::Nodes nodes{{
    {std::nullopt, Id::Online},     // Root
    {Id::Root, Id::Idle},          // Online
    {Id::Online, std::nullopt},    // Idle
    {Id::Online, Id::Recording},  // Session
    {Id::Session, std::nullopt},   // Recording
    {Id::Session, std::nullopt},   // Paused
    {Id::Root, Id::Standby},       // Offline
    {Id::Offline, std::nullopt},   // Standby
    {Id::Offline, std::nullopt}    // Service
}};

} // namespace hsm_test::branching
