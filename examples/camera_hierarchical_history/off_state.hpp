// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"

namespace examples::camera_hierarchical_history {

class OffState final : public hsm::objects::State<Id, Event> {
public:
    OffState() = default;
    OffState(const OffState&) = default;
    OffState(OffState&&) = default;
    OffState& operator=(const OffState&) = default;
    OffState& operator=(OffState&&) = default;
    ~OffState() override = default;

    // Choose ordinary, shallow-history, or deep-history entry into On.
    Reaction handle(const Event& event) noexcept override {
        using hsm::HistoryEntry;
        using hsm::objects::TransitionKind;
        switch (event) {
        case Event::PowerOn:
            return Reaction::go(Id::On);
        case Event::ResumeShallow:
            return Reaction::go(Id::On, TransitionKind::External, HistoryEntry::Shallow);
        case Event::ResumeDeep:
            return Reaction::go(Id::On, TransitionKind::External, HistoryEntry::Deep);
        default:
            return {};
        }
    }
};

} // namespace examples::camera_hierarchical_history
