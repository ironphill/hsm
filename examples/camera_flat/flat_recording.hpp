// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"
namespace recorder {
class FlatRecording final : public Node {
public:
    explicit FlatRecording(Trace& trace) : _trace(trace) {}
    void finish_at(const Node& preview) { _preview = &preview; }

private:
    Reaction handle(const Event& event) const noexcept override {
        if (event == Event::FrameReady)
            return Reaction::handled();
        return event == Event::FinishClip && _preview ? Reaction::go(*_preview)
                                                      : Reaction::unhandled();
    }
    void on_entry() noexcept override { _trace.add(Action::OpenClip); }
    void on_exit() noexcept override { _trace.add(Action::CloseClip); }
    void on_handled(const Event&) noexcept override { _trace.add(Action::WriteFrame); }
    Trace& _trace;
    const Node* _preview = nullptr;
};
} // namespace recorder
