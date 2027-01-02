// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"
namespace recorder {
class On final : public Node {
public:
    explicit On(Trace& trace, const Node& off) : _trace(trace), _off(off) {}

private:
    Reaction handle(const Event& event) const noexcept override {
        return event == Event::PowerOff ? Reaction::go(_off) : Reaction::unhandled();
    }
    void on_entry() noexcept override { _trace.add(Action::PowerOn); }
    void on_exit() noexcept override { _trace.add(Action::PowerDown); }
    Trace& _trace;
    const Node& _off;
};
} // namespace recorder
