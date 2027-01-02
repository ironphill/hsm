// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"
namespace camera {
class Missing final : public Node {
public:
    Missing(Context& context, const Node& ready) : _context(context), _ready(ready) {}

private:
    Reaction handle(const Event& event) const noexcept override {
        if (event == Event::ClipInterrupted)
            return Reaction::handled();
        return event == Event::MediumInserted ? Reaction::go(_ready) : Reaction::unhandled();
    }
    void on_entry() noexcept override { _context.log("Storage missing"); }
    void on_handled(const Event&) noexcept override { _context.log("Flag clip for recovery"); }
    Context& _context;
    const Node& _ready;
};
} // namespace camera
