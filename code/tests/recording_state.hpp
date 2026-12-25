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

    bool operator==(const StateCall& other) const noexcept
    {
        return hook == other.hook && state == other.state && event == other.event &&
               target == other.target;
    }
};

// Return a test-selected reply and record every call from the machine.
template<class Id, class Event>
class RecordingState final : public hsm::objects::State<Id, Event> {
public:
    using Call = StateCall<Id, Event>;
    using Reply = hsm::objects::EventResult<Id>;

    RecordingState(Id id, Trace<Call>& trace) noexcept : id_(id), trace_(trace) {}

    Reply handle(const Event& event) noexcept override
    {
        record({Hook::Handle, id_, event});
        return reply;
    }

    void on_entry() noexcept override { record({Hook::Entry, id_}); }
    void on_exit() noexcept override { record({Hook::Exit, id_}); }

    void on_transition(const Event& event, Id target) noexcept override
    {
        record({Hook::Transition, id_, event, target});
    }

    Reply reply{};
    std::function<void(const Call&)> observe;

private:
    void record(const Call& call) noexcept
    {
        trace_.add(call);
        if (observe) {
            observe(call);
        }
    }

    Id id_;
    Trace<Call>& trace_;
};

} // namespace hsm_test
