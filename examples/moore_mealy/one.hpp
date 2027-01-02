// Copyright (c) 2027 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"

namespace pattern {
class One final : public Node {
public:
    void on_zero(const Node& target) noexcept { _one_zero = &target; }

private:
    Reaction handle(const Bit& bit) const noexcept override {
        if (!_one_zero)
            return Reaction::unhandled();
        return bit == Bit::Zero ? Reaction::go(*_one_zero) : Reaction::handled();
    }
    const Node* _one_zero = nullptr;
};
} // namespace pattern
