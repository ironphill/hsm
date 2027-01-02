// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"
namespace camera {
class Preview final : public Node {
public:
    Preview(Context& context, const Node& ready) : _context(context), _ready(ready) {}
    void record_to(const Node& recording) { _recording = &recording; }

private:
    Reaction handle(const Event& event) const noexcept override {
        if (event == Event::StorageUnavailable)
            return Reaction::handled();
        if (event == Event::StartClip && _ready.is_active() && _recording)
            return Reaction::go(*_recording);
        return Reaction::unhandled();
    }
    void on_entry() noexcept override { _context.log("Show preview"); }
    void on_handled(const Event&) noexcept override {
        _context.log("Disable clip recording control");
    }
    Context& _context;
    const Node& _ready;
    const Node* _recording = nullptr;
};
} // namespace camera
