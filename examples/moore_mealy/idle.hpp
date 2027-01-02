// Copyright (c) 2027 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"

namespace pattern {
class Idle final : public Node {
public:
    explicit Idle(const Node& one) : _one(one) {}

private:
    Reaction handle(const Bit& bit) const noexcept override {
        return bit == Bit::One ? Reaction::go(_one) : Reaction::handled();
    }
    const Node& _one;
};
} // namespace pattern
