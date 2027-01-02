// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"
namespace recorder {
class Off final : public Node {
public:
    void power_up_to(const Node& on) { _on = &on; }

private:
    Reaction handle(const Event& event) const noexcept override {
        if (!_on)
            return Reaction::unhandled();
        using hsm::tree::TransitionKind;
        if (event == Event::PowerOn)
            return Reaction::go(*_on);
        if (event == Event::ResumeShallow)
            return Reaction::go(*_on, TransitionKind::External, hsm::HistoryEntry::Shallow);
        if (event == Event::ResumeDeep)
            return Reaction::go(*_on, TransitionKind::External, hsm::HistoryEntry::Deep);
        return Reaction::unhandled();
    }
    const Node* _on = nullptr;
};
} // namespace recorder
