// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"
namespace recorder {
class Preview final : public Node {
public:
    explicit Preview(Trace& trace, const Node& destination)
        : _trace(trace), _destination(destination) {}

private:
    Reaction handle(const Event& event) const noexcept override {
        return event == Event::StartClip ? Reaction::go(_destination) : Reaction::unhandled();
    }
    void on_entry() noexcept override { _trace.add(Action::ShowPreview); }
    Trace& _trace;
    const Node& _destination;
};
} // namespace recorder
