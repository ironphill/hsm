// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"
namespace recorder {
class Paused final : public Node {
public:
    explicit Paused(Trace& trace) : _trace(trace) {}
    void resume_to(const Node& recording) { _recording = &recording; }

private:
    Reaction handle(const Event& event) const noexcept override {
        if (event == Event::FrameReady)
            return Reaction::handled();
        return event == Event::Resume && _recording ? Reaction::go(*_recording)
                                                    : Reaction::unhandled();
    }
    void on_entry() noexcept override { _trace.add(Action::ShowPaused); }
    Trace& _trace;
    const Node* _recording = nullptr;
};
} // namespace recorder
