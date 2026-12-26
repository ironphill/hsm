// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include <optional>

namespace hsm {

enum class DispatchResult { InactiveOrBusy, Unhandled, Handled };

enum class TransitionKind { External, Local };

// Records a selected region transition, including its declaring state,
// declared target, resolved destination leaf, and transition kind.
template<class State>
struct RegionTransition {
    RegionTransition() = default;
    RegionTransition(const RegionTransition&) = default;
    RegionTransition(RegionTransition&&) = default;
    RegionTransition& operator=(const RegionTransition&) = default;
    RegionTransition& operator=(RegionTransition&&) = default;
    ~RegionTransition() = default;

    State declaring_source;
    State declared_target;
    State next_leaf;
    TransitionKind kind = TransitionKind::External;
};

// Reports whether a region consumed an event and whether it chose a transition.
template<class State>
struct RegionDecision {
    RegionDecision() = default;
    RegionDecision(const RegionDecision&) = default;
    RegionDecision(RegionDecision&&) = default;
    RegionDecision& operator=(const RegionDecision&) = default;
    RegionDecision& operator=(RegionDecision&&) = default;
    ~RegionDecision() = default;

    bool consumed = false;
    std::optional<RegionTransition<State>> transition;
};

} // namespace hsm
