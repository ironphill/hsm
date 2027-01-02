// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"
namespace recorder {
class Clip final : public Node {
public:
    explicit Clip(Trace& trace) : _trace(trace) {}
    void finish_at(const Node& preview) { _preview = &preview; }

private:
    Reaction handle(const Event& event) const noexcept override {
        return event == Event::FinishClip && _preview ? Reaction::go(*_preview)
                                                      : Reaction::unhandled();
    }
    void on_entry() noexcept override { _trace.add(Action::OpenClip); }
    void on_exit() noexcept override { _trace.add(Action::CloseClip); }
    void on_transition(const Event&, const Node&) noexcept override {
        _trace.add(Action::FinishClip);
    }
    Trace& _trace;
    const Node* _preview = nullptr;
};
} // namespace recorder
