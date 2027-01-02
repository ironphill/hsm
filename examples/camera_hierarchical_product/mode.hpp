// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"

namespace camera {
// One event per outer mode. The Live node also contains the two regions.
class Mode final : public Node {
public:
    explicit Mode(Event trigger,
                  hsm::tree::Composition composition = hsm::tree::Composition::Exclusive,
                  const char* enter = nullptr, const char* leave = nullptr)
        : Node(composition), _trigger(trigger), _enter(enter), _exit_label(leave) {}
    void target(const Node& state) noexcept { _target = &state; }

private:
    Reaction handle(const Event& event) const noexcept override {
        return _target && event == _trigger ? Reaction::go(*_target) : Reaction::unhandled();
    }
    void on_entry() noexcept override {
        if (_enter)
            std::puts(_enter);
    }
    void on_exit() noexcept override {
        if (_exit_label)
            std::puts(_exit_label);
    }
    Event _trigger;
    const char* _enter;
    const char* _exit_label;
    const Node* _target = nullptr;
};
} // namespace camera
