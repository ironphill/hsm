// Copyright (c) 2027 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "../types.hpp"

namespace pattern::moore {
class OneZero final : public Node {
public:
    OneZero(const Node& idle, const Node& detected) : _idle(idle), _detected(detected) {}

private:
    Reaction handle(const Bit& bit) const noexcept override {
        return Reaction::go(bit == Bit::One ? _detected : _idle);
    }

    const Node& _idle;
    const Node& _detected;
};
} // namespace pattern::moore
