// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"
namespace camera {
class Recording final : public Node {
public:
    Recording(Context& context, const Node& preview) : _context(context), _preview(preview) {}

private:
    Reaction handle(const Event& event) const noexcept override {
        if (event == Event::FrameReady)
            return Reaction::handled();
        return event == Event::MediumRemoved ? Reaction::go(_preview) : Reaction::unhandled();
    }
    void on_entry() noexcept override { _context.log("Open clip"); }
    void on_exit() noexcept override { _context.log("Stop accepting clip frames"); }
    void on_handled(const Event&) noexcept override { _context.log("Write clip frame"); }
    void on_transition(const Event&, const Node&) noexcept override {
        _context.log("Mark clip interrupted");
        _context.queue.post(Event::ClipInterrupted);
    }
    Context& _context;
    const Node& _preview;
};
} // namespace camera
