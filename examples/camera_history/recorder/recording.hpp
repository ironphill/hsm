// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"
namespace recorder {
class Recording final : public Node {
public:
    explicit Recording(Trace& trace, const Node& paused) : _trace(trace), _paused(paused) {}

private:
    Reaction handle(const Event& event) const noexcept override {
        if (event == Event::FrameReady)
            return Reaction::handled();
        return event == Event::Pause ? Reaction::go(_paused) : Reaction::unhandled();
    }
    void on_handled(const Event&) noexcept override { _trace.add(Action::WriteFrame); }
    void on_entry() noexcept override { _trace.add(Action::EnableFrameWrites); }
    void on_exit() noexcept override { _trace.add(Action::SuspendFrameWrites); }
    Trace& _trace;
    const Node& _paused;
};
} // namespace recorder
