// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"
namespace camera {
class Ready final : public Node {
public:
    explicit Ready(Context& context) : _context(context) {}
    void removal_target(const Node& missing) { _missing = &missing; }

private:
    Reaction handle(const Event& event) const noexcept override {
        return event == Event::MediumRemoved && _missing ? Reaction::go(*_missing)
                                                         : Reaction::unhandled();
    }
    void on_entry() noexcept override { _context.log("Storage ready"); }
    void on_transition(const Event&, const Node&) noexcept override {
        _context.queue.post(Event::StorageUnavailable);
    }
    Context& _context;
    const Node* _missing = nullptr;
};
} // namespace camera
