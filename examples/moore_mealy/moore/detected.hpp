// Copyright (c) 2027 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "../types.hpp"

namespace pattern::moore {
class Detected final : public Node {
public:
    explicit Detected(const Node& one) : _one(one) {}
    void on_zero(const Node& target) noexcept { _one_zero = &target; }

private:
    Reaction handle(const Bit& bit) const noexcept override {
        if (!_one_zero)
            return Reaction::unhandled();
        // The final 1 of a match can begin another 101.
        return Reaction::go(bit == Bit::One ? _one : *_one_zero);
    }
    const Node& _one;
    const Node* _one_zero = nullptr;
};
} // namespace pattern::moore
