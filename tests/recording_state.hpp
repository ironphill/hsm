// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "test_support.hpp"

#include "hsm/state.hpp"

#include <functional>
#include <optional>

namespace hsm_test {

enum class Hook { Entry, Handle, Exit, Transition };

template<class Id, class Event>
struct StateCall {
    Hook hook;
    Id state;
    std::optional<Event> event{};
    std::optional<Id> target{};

    bool operator==(const StateCall& other) const noexcept {
        return hook == other.hook && state == other.state && event == other.event &&
               target == other.target;
    }
};

// Return a test-selected reaction and record every call from the machine.
template<class Id, class Event>
class RecordingState final : public hsm::objects::State<Id, Event> {
public:
    using Call = StateCall<Id, Event>;
    using Reaction = hsm::objects::EventResult<Id>;

    RecordingState(Id id, Trace<Call>& trace) noexcept : _id(id), _trace(trace) {}

    Reaction handle(const Event& event) noexcept override {
        record({Hook::Handle, _id, event});
        return reaction;
    }

    void on_entry() noexcept override { record({Hook::Entry, _id}); }
    void on_exit() noexcept override { record({Hook::Exit, _id}); }

    void on_transition(const Event& event, Id target) noexcept override {
        record({Hook::Transition, _id, event, target});
    }

    Reaction reaction{};
    std::function<void(const Call&)> observe;

private:
    void record(const Call& call) noexcept {
        _trace.add(call);
        if (observe) {
            observe(call);
        }
    }

    Id _id;
    Trace<Call>& _trace;
};

} // namespace hsm_test
