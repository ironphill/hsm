// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "recording_state.hpp"
#include "test_support.hpp"

#include "hsm/flat_machine.hpp"

#include <cstddef>
#include <optional>
#include <type_traits>

namespace {

enum class Id { First, Second, Count };
enum class Event { Step, Nested };
using Machine = hsm::objects::FlatMachine<Id, Event, 2>;
using Probe = hsm_test::RecordingState<Id, Event>;
using Reply = Probe::Reply;
using hsm::HistoryEntry;
using hsm::objects::DispatchResult;
using hsm::objects::Outcome;
using hsm::objects::TransitionKind;
using hsm_test::Hook;

struct Fixture {
    hsm_test::Trace<Probe::Call> trace;
    Probe first{Id::First, trace};
    Probe second{Id::Second, trace};
    Machine machine{{first, second}};
};

void registry_uses_live_references() {
    using StateRef = Machine::Registry::value_type;
    static_assert(std::is_constructible_v<StateRef, Probe&>);
    static_assert(!std::is_constructible_v<StateRef, Probe&&>);
    static_assert(!std::is_constructible_v<StateRef, std::nullptr_t>);
    static_assert(!std::is_default_constructible_v<Machine::Registry>);

    hsm_test::Trace<Probe::Call> trace;
    Probe first{Id::First, trace};
    Probe second{Id::Second, trace};
    Machine::Registry registry{first, second};
    Machine machine{registry};
    registry[0] = StateRef{second};
    first.reply = Reply::handled();

    HSM_CHECK(machine.start(Id::First));
    HSM_CHECK(machine.dispatch(Event::Step) == DispatchResult::Handled);
    HSM_CHECK(machine.stop());
    HSM_CHECK(trace.matches({{Hook::Entry, Id::First},
                             {Hook::Handle, Id::First, Event::Step},
                             {Hook::Exit, Id::First}}));
}

void start_stop_and_restart() {
    Fixture f;
    HSM_CHECK(!f.machine.current());
    HSM_CHECK(!f.machine.stop());
    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::InactiveOrBusy);

    HSM_CHECK(f.machine.start(Id::Second));
    HSM_CHECK(f.machine.current() == Id::Second);
    HSM_CHECK(!f.machine.start(Id::First));
    HSM_CHECK(f.machine.current() == Id::Second);
    HSM_CHECK(f.machine.stop());
    HSM_CHECK(!f.machine.current());
    HSM_CHECK(!f.machine.stop());

    HSM_CHECK(f.machine.start(Id::First));
    HSM_CHECK(f.machine.current() == Id::First);
    HSM_CHECK(f.machine.stop());
    HSM_CHECK(f.trace.matches({{Hook::Entry, Id::Second},
                               {Hook::Exit, Id::Second},
                               {Hook::Entry, Id::First},
                               {Hook::Exit, Id::First}}));
}

void invalid_initial_ids() {
    Fixture f;
    HSM_CHECK(!f.machine.start(static_cast<Id>(-1)));
    HSM_CHECK(!f.machine.start(Id::Count));
    HSM_CHECK(!f.machine.current());
    HSM_CHECK(f.trace.matches({}));
    HSM_CHECK(f.machine.start(Id::First));
    HSM_CHECK(f.machine.stop());
}

void handled_and_unhandled_events() {
    Fixture f;
    HSM_CHECK(f.machine.start(Id::First));
    f.trace.clear();
    f.second.reply = Reply::go(Id::First);

    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Unhandled);
    HSM_CHECK(f.machine.current() == Id::First);
    f.first.reply = Reply::handled();
    HSM_CHECK(f.machine.dispatch(Event::Nested) == DispatchResult::Handled);
    HSM_CHECK(f.machine.current() == Id::First);
    HSM_CHECK(f.trace.matches(
        {{Hook::Handle, Id::First, Event::Step}, {Hook::Handle, Id::First, Event::Nested}}));
    HSM_CHECK(f.machine.stop());
}

void external_transition_order() {
    Fixture f;
    HSM_CHECK(f.machine.start(Id::First));
    f.trace.clear();
    f.first.reply = Reply::go(Id::Second);

    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    HSM_CHECK(f.machine.current() == Id::Second);
    HSM_CHECK(f.trace.matches({{Hook::Handle, Id::First, Event::Step},
                               {Hook::Exit, Id::First},
                               {Hook::Transition, Id::First, Event::Step, Id::Second},
                               {Hook::Entry, Id::Second}}));
    HSM_CHECK(f.machine.stop());
}

void external_self_transition() {
    Fixture f;
    HSM_CHECK(f.machine.start(Id::First));
    f.trace.clear();
    f.first.reply = Reply::go(Id::First);

    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    HSM_CHECK(f.machine.current() == Id::First);
    HSM_CHECK(f.trace.matches({{Hook::Handle, Id::First, Event::Step},
                               {Hook::Exit, Id::First},
                               {Hook::Transition, Id::First, Event::Step, Id::First},
                               {Hook::Entry, Id::First}}));
    HSM_CHECK(f.machine.stop());
}

void invalid_transitions_are_rejected() {
    Fixture f;
    HSM_CHECK(f.machine.start(Id::First));
    const Reply invalid[] = {{Outcome::Transition, std::nullopt},
                             Reply::go(static_cast<Id>(-1)),
                             Reply::go(Id::Count),
                             Reply::go(Id::Second, TransitionKind::Local),
                             Reply::go(Id::Second, TransitionKind::External, HistoryEntry::Shallow),
                             Reply::go(Id::Second, TransitionKind::External, HistoryEntry::Deep)};
    for (const auto& reply : invalid) {
        f.trace.clear();
        f.first.reply = reply;
        HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::InvalidTransition);
        HSM_CHECK(f.machine.current() == Id::First);
        HSM_CHECK(f.trace.matches({{Hook::Handle, Id::First, Event::Step}}));
    }
    HSM_CHECK(f.machine.stop());
}

void reentrant_operations_are_rejected() {
    Fixture f;
    std::optional<Id> published;
    std::size_t observations = 0;
    bool observing = false;
    const auto probe = [&](const Probe::Call&) noexcept {
        HSM_CHECK(!observing);
        observing = true;
        HSM_CHECK(f.machine.current() == published);
        HSM_CHECK(!f.machine.start(Id::First));
        HSM_CHECK(!f.machine.stop());
        HSM_CHECK(f.machine.dispatch(Event::Nested) == DispatchResult::InactiveOrBusy);
        ++observations;
        observing = false;
    };
    f.first.observe = probe;
    f.second.observe = probe;
    f.first.reply = Reply::go(Id::Second);

    HSM_CHECK(f.machine.start(Id::First));
    published = Id::First;
    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    published = Id::Second;
    HSM_CHECK(f.machine.stop());
    HSM_CHECK(!f.machine.current());
    HSM_CHECK(observations == 6);
}

} // namespace

int main(int argc, char** argv) {
    return hsm_test::run(
        argc, argv,
        {HSM_TEST_CASE(registry_uses_live_references), HSM_TEST_CASE(start_stop_and_restart),
         HSM_TEST_CASE(invalid_initial_ids), HSM_TEST_CASE(handled_and_unhandled_events),
         HSM_TEST_CASE(external_transition_order), HSM_TEST_CASE(external_self_transition),
         HSM_TEST_CASE(invalid_transitions_are_rejected),
         HSM_TEST_CASE(reentrant_operations_are_rejected)});
}
