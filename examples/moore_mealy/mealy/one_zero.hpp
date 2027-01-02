// Copyright (c) 2027 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "../types.hpp"

namespace pattern::mealy {
class OneZero final : public Node {
public:
    OneZero(const Node& idle, const Node& one) : _idle(idle), _one(one) {}

    void clear_pulse() noexcept { _pulse = false; }
    bool pulse() const noexcept { return _pulse; }

private:
    Reaction handle(const Bit& bit) const noexcept override {
        return Reaction::go(bit == Bit::One ? _one : _idle);
    }

    void on_transition(const Bit& bit, const Node&) noexcept override {
        // Only a 1 received in OneZero completes the pattern.
        _pulse = bit == Bit::One;
    }
    bool _pulse = false;

    const Node& _idle;
    const Node& _one;
};
} // namespace pattern::mealy
