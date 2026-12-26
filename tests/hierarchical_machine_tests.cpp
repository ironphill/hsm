// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "branching_model.hpp"
#include "recording_state.hpp"
#include "test_support.hpp"

#include "hsm/hierarchical_machine.hpp"

#include <array>
#include <cstddef>
#include <optional>

namespace {

enum class Event { Step, Nested };
using hsm::HistoryEntry;
using hsm::objects::DispatchResult;
using hsm::objects::Outcome;
using hsm::objects::TransitionKind;
using hsm_test::Hook;
using hsm_test::branching::Id;
using hsm_test::branching::Model;
using hsm_test::branching::nodes;
using hsm_test::branching::state_count;
using Machine = hsm::objects::HierarchicalMachine<Id, Event, state_count>;
using Probe = hsm_test::RecordingState<Id, Event>;
using Reaction = Probe::Reaction;

struct States {
    hsm_test::Trace<Probe::Call> trace;
    std::array<Probe, state_count> objects{
        Probe{Id::Root, trace},    Probe{Id::Online, trace},    Probe{Id::Idle, trace},
        Probe{Id::Session, trace}, Probe{Id::Recording, trace}, Probe{Id::Paused, trace},
        Probe{Id::Offline, trace}, Probe{Id::Standby, trace},   Probe{Id::Service, trace}};

    Probe& operator[](Id id) noexcept { return objects[static_cast<std::size_t>(id)]; }

    Machine::Registry registry() noexcept {
        Machine::Registry result{};
        for (std::size_t i = 0; i < objects.size(); ++i) {
            result[i] = &objects[i];
        }
        return result;
    }
};

struct Fixture {
    States states;
    const Model model{nodes};
    Machine machine{model, states.registry()};
};

struct HistoryFixture {
    States states;
    hsm::History<Id, state_count> history{nodes};
    Machine machine{history, states.registry()};
};

void reach_recording(Machine& machine, States& states) {
    states[Id::Idle].reaction = Reaction::go(Id::Session);
    HSM_CHECK(machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    HSM_CHECK(machine.active_leaf() == Id::Recording);
    states.trace.clear();
}

void reach_paused(Machine& machine, States& states) {
    reach_recording(machine, states);
    states[Id::Recording].reaction = Reaction::go(Id::Paused);
    HSM_CHECK(machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    HSM_CHECK(machine.active_leaf() == Id::Paused);
    states.trace.clear();
}

void start_stop_and_restart() {
    Fixture f;
    HSM_CHECK(!f.machine.active_leaf());
    HSM_CHECK(!f.machine.stop());
    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::InactiveOrBusy);

    HSM_CHECK(f.machine.start());
    HSM_CHECK(f.machine.active_leaf() == Id::Idle);
    HSM_CHECK(!f.machine.start());
    HSM_CHECK(f.machine.stop());
    HSM_CHECK(!f.machine.active_leaf());
    HSM_CHECK(!f.machine.stop());
    HSM_CHECK(f.states.trace.matches({{Hook::Entry, Id::Root},
                                      {Hook::Entry, Id::Online},
                                      {Hook::Entry, Id::Idle},
                                      {Hook::Exit, Id::Idle},
                                      {Hook::Exit, Id::Online},
                                      {Hook::Exit, Id::Root}}));
    f.states.trace.clear();
    HSM_CHECK(f.machine.start());
    HSM_CHECK(f.machine.active_leaf() == Id::Idle);
    HSM_CHECK(f.states.trace.matches(
        {{Hook::Entry, Id::Root}, {Hook::Entry, Id::Online}, {Hook::Entry, Id::Idle}}));
    HSM_CHECK(f.machine.stop());
}

void rejects_invalid_model() {
    States states;
    auto malformed = nodes;
    malformed[static_cast<std::size_t>(Id::Root)].initial_child.reset();
    const Model model{malformed};
    Machine machine{model, states.registry()};
    HSM_CHECK(!machine.start());
    HSM_CHECK(!machine.active_leaf());
    HSM_CHECK(machine.dispatch(Event::Step) == DispatchResult::InactiveOrBusy);
    HSM_CHECK(states.trace.matches({}));
}

void rejects_incomplete_registry() {
    States states;
    const Model model{nodes};
    auto registry = states.registry();
    registry[static_cast<std::size_t>(Id::Service)] = nullptr;
    Machine machine{model, registry};
    HSM_CHECK(!machine.start());
    HSM_CHECK(!machine.active_leaf());
    HSM_CHECK(states.trace.matches({}));
}

void leaf_can_handle_without_bubbling() {
    Fixture f;
    HSM_CHECK(f.machine.start());
    f.states.trace.clear();
    f.states[Id::Idle].reaction = Reaction::handled();
    f.states[Id::Online].reaction = Reaction::go(Id::Offline);

    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Handled);
    HSM_CHECK(f.machine.active_leaf() == Id::Idle);
    HSM_CHECK(f.states.trace.matches({{Hook::Handle, Id::Idle, Event::Step}}));
    HSM_CHECK(f.machine.stop());
}

void unhandled_event_bubbles_to_root() {
    Fixture f;
    HSM_CHECK(f.machine.start());
    reach_recording(f.machine, f.states);

    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Unhandled);
    HSM_CHECK(f.machine.active_leaf() == Id::Recording);
    HSM_CHECK(f.states.trace.matches({{Hook::Handle, Id::Recording, Event::Step},
                                      {Hook::Handle, Id::Session, Event::Step},
                                      {Hook::Handle, Id::Online, Event::Step},
                                      {Hook::Handle, Id::Root, Event::Step}}));
    HSM_CHECK(f.machine.stop());
}

void parent_transition_exits_active_branch() {
    Fixture f;
    HSM_CHECK(f.machine.start());
    reach_recording(f.machine, f.states);
    f.states[Id::Online].reaction = Reaction::go(Id::Offline);

    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    HSM_CHECK(f.machine.active_leaf() == Id::Standby);
    HSM_CHECK(f.states.trace.matches({{Hook::Handle, Id::Recording, Event::Step},
                                      {Hook::Handle, Id::Session, Event::Step},
                                      {Hook::Handle, Id::Online, Event::Step},
                                      {Hook::Exit, Id::Recording},
                                      {Hook::Exit, Id::Session},
                                      {Hook::Exit, Id::Online},
                                      {Hook::Transition, Id::Online, Event::Step, Id::Offline},
                                      {Hook::Entry, Id::Offline},
                                      {Hook::Entry, Id::Standby}}));
    HSM_CHECK(f.machine.stop());
}

void composite_target_enters_default_child() {
    Fixture f;
    HSM_CHECK(f.machine.start());
    f.states.trace.clear();
    f.states[Id::Idle].reaction = Reaction::go(Id::Session);

    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    HSM_CHECK(f.machine.active_leaf() == Id::Recording);
    HSM_CHECK(f.states.trace.matches({{Hook::Handle, Id::Idle, Event::Step},
                                      {Hook::Exit, Id::Idle},
                                      {Hook::Transition, Id::Idle, Event::Step, Id::Session},
                                      {Hook::Entry, Id::Session},
                                      {Hook::Entry, Id::Recording}}));
    HSM_CHECK(f.machine.stop());
}

void sibling_transition_retains_common_parent() {
    Fixture f;
    HSM_CHECK(f.machine.start());
    reach_recording(f.machine, f.states);
    f.states[Id::Recording].reaction = Reaction::go(Id::Paused);

    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    HSM_CHECK(f.machine.active_leaf() == Id::Paused);
    HSM_CHECK(f.states.trace.matches({{Hook::Handle, Id::Recording, Event::Step},
                                      {Hook::Exit, Id::Recording},
                                      {Hook::Transition, Id::Recording, Event::Step, Id::Paused},
                                      {Hook::Entry, Id::Paused}}));
    HSM_CHECK(f.machine.stop());
}

void external_self_transition() {
    Fixture f;
    HSM_CHECK(f.machine.start());
    f.states.trace.clear();
    f.states[Id::Idle].reaction = Reaction::go(Id::Idle);

    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    HSM_CHECK(f.machine.active_leaf() == Id::Idle);
    HSM_CHECK(f.states.trace.matches({{Hook::Handle, Id::Idle, Event::Step},
                                      {Hook::Exit, Id::Idle},
                                      {Hook::Transition, Id::Idle, Event::Step, Id::Idle},
                                      {Hook::Entry, Id::Idle}}));
    HSM_CHECK(f.machine.stop());
}

void external_composite_to_descendant() {
    Fixture f;
    HSM_CHECK(f.machine.start());
    reach_recording(f.machine, f.states);
    f.states[Id::Session].reaction = Reaction::go(Id::Paused);

    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    HSM_CHECK(f.machine.active_leaf() == Id::Paused);
    HSM_CHECK(f.states.trace.matches({{Hook::Handle, Id::Recording, Event::Step},
                                      {Hook::Handle, Id::Session, Event::Step},
                                      {Hook::Exit, Id::Recording},
                                      {Hook::Exit, Id::Session},
                                      {Hook::Transition, Id::Session, Event::Step, Id::Paused},
                                      {Hook::Entry, Id::Session},
                                      {Hook::Entry, Id::Paused}}));
    HSM_CHECK(f.machine.stop());
}

void local_transition_retains_declaring_composite() {
    Fixture f;
    HSM_CHECK(f.machine.start());
    reach_recording(f.machine, f.states);
    f.states[Id::Session].reaction = Reaction::go(Id::Paused, TransitionKind::Local);

    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    HSM_CHECK(f.machine.active_leaf() == Id::Paused);
    HSM_CHECK(f.states.trace.matches({{Hook::Handle, Id::Recording, Event::Step},
                                      {Hook::Handle, Id::Session, Event::Step},
                                      {Hook::Exit, Id::Recording},
                                      {Hook::Transition, Id::Session, Event::Step, Id::Paused},
                                      {Hook::Entry, Id::Paused}}));
    HSM_CHECK(f.machine.stop());
}

void local_transition_enters_nested_defaults() {
    Fixture f;
    HSM_CHECK(f.machine.start());
    f.states.trace.clear();
    f.states[Id::Online].reaction = Reaction::go(Id::Session, TransitionKind::Local);

    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    HSM_CHECK(f.machine.active_leaf() == Id::Recording);
    HSM_CHECK(f.states.trace.matches({{Hook::Handle, Id::Idle, Event::Step},
                                      {Hook::Handle, Id::Online, Event::Step},
                                      {Hook::Exit, Id::Idle},
                                      {Hook::Transition, Id::Online, Event::Step, Id::Session},
                                      {Hook::Entry, Id::Session},
                                      {Hook::Entry, Id::Recording}}));
    HSM_CHECK(f.machine.stop());
}

void invalid_local_transitions_are_rejected() {
    Fixture f;
    HSM_CHECK(f.machine.start());
    for (const Id target : {Id::Online, Id::Offline, Id::Root}) {
        f.states.trace.clear();
        f.states[Id::Online].reaction = Reaction::go(target, TransitionKind::Local);
        HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::InvalidTransition);
        HSM_CHECK(f.machine.active_leaf() == Id::Idle);
        HSM_CHECK(f.states.trace.matches(
            {{Hook::Handle, Id::Idle, Event::Step}, {Hook::Handle, Id::Online, Event::Step}}));
    }
    HSM_CHECK(f.machine.stop());
}

void invalid_transition_preserves_active_path() {
    Fixture f;
    HSM_CHECK(f.machine.start());
    const Reaction invalid[] = {
        {Outcome::Transition, std::nullopt},
        Reaction::go(static_cast<Id>(-1)),
        Reaction::go(Id::Count),
        Reaction::go(Id::Session, TransitionKind::External, HistoryEntry::Deep)};
    f.states[Id::Online].reaction = Reaction::go(Id::Offline);
    for (const auto& reaction : invalid) {
        f.states.trace.clear();
        f.states[Id::Idle].reaction = reaction;
        HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::InvalidTransition);
        HSM_CHECK(f.machine.active_leaf() == Id::Idle);
        HSM_CHECK(f.states.trace.matches({{Hook::Handle, Id::Idle, Event::Step}}));
    }
    HSM_CHECK(f.machine.stop());
}

void root_transition_reenters_root() {
    Fixture f;
    HSM_CHECK(f.machine.start());
    f.states.trace.clear();
    f.states[Id::Root].reaction = Reaction::go(Id::Offline);

    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    HSM_CHECK(f.machine.active_leaf() == Id::Standby);
    HSM_CHECK(f.states.trace.matches({{Hook::Handle, Id::Idle, Event::Step},
                                      {Hook::Handle, Id::Online, Event::Step},
                                      {Hook::Handle, Id::Root, Event::Step},
                                      {Hook::Exit, Id::Idle},
                                      {Hook::Exit, Id::Online},
                                      {Hook::Exit, Id::Root},
                                      {Hook::Transition, Id::Root, Event::Step, Id::Offline},
                                      {Hook::Entry, Id::Root},
                                      {Hook::Entry, Id::Offline},
                                      {Hook::Entry, Id::Standby}}));
    HSM_CHECK(f.machine.stop());
}

void history_entry_restores_requested_depth() {
    struct Expectation {
        HistoryEntry entry;
        Id leaf;
    };
    constexpr Expectation expectations[] = {{HistoryEntry::Initial, Id::Idle},
                                            {HistoryEntry::Shallow, Id::Recording},
                                            {HistoryEntry::Deep, Id::Paused}};
    for (const auto& expected : expectations) {
        HistoryFixture f;
        HSM_CHECK(f.machine.start());
        reach_paused(f.machine, f.states);
        f.states[Id::Online].reaction = Reaction::go(Id::Offline);
        HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
        HSM_CHECK(f.machine.active_leaf() == Id::Standby);
        f.states.trace.clear();
        f.states[Id::Standby].reaction =
            Reaction::go(Id::Online, TransitionKind::External, expected.entry);

        HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
        HSM_CHECK(f.machine.active_leaf() == expected.leaf);
        if (expected.entry == HistoryEntry::Initial) {
            HSM_CHECK(
                f.states.trace.matches({{Hook::Handle, Id::Standby, Event::Step},
                                        {Hook::Exit, Id::Standby},
                                        {Hook::Exit, Id::Offline},
                                        {Hook::Transition, Id::Standby, Event::Step, Id::Online},
                                        {Hook::Entry, Id::Online},
                                        {Hook::Entry, Id::Idle}}));
        } else {
            HSM_CHECK(
                f.states.trace.matches({{Hook::Handle, Id::Standby, Event::Step},
                                        {Hook::Exit, Id::Standby},
                                        {Hook::Exit, Id::Offline},
                                        {Hook::Transition, Id::Standby, Event::Step, Id::Online},
                                        {Hook::Entry, Id::Online},
                                        {Hook::Entry, Id::Session},
                                        {Hook::Entry, expected.leaf}}));
        }
        HSM_CHECK(f.machine.stop());
    }
}

void history_entry_rejects_leaf_target() {
    HistoryFixture f;
    HSM_CHECK(f.machine.start());
    for (const auto entry : {HistoryEntry::Shallow, HistoryEntry::Deep}) {
        f.states.trace.clear();
        f.states[Id::Idle].reaction = Reaction::go(Id::Paused, TransitionKind::External, entry);
        HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::InvalidTransition);
        HSM_CHECK(f.machine.active_leaf() == Id::Idle);
        HSM_CHECK(f.states.trace.matches({{Hook::Handle, Id::Idle, Event::Step}}));
    }
    HSM_CHECK(f.machine.stop());
}

void shutdown_records_history() {
    HistoryFixture f;
    HSM_CHECK(f.machine.start());
    reach_paused(f.machine, f.states);
    HSM_CHECK(f.machine.stop());
    HSM_CHECK(!f.machine.active_leaf());
    HSM_CHECK(f.states.trace.matches({{Hook::Exit, Id::Paused},
                                      {Hook::Exit, Id::Session},
                                      {Hook::Exit, Id::Online},
                                      {Hook::Exit, Id::Root}}));
    HSM_CHECK(f.history.resolve(Id::Root, HistoryEntry::Deep) == Id::Paused);
    HSM_CHECK(f.machine.start());
    HSM_CHECK(f.machine.active_leaf() == Id::Idle);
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
        HSM_CHECK(f.machine.active_leaf() == published);
        HSM_CHECK(!f.machine.start());
        HSM_CHECK(!f.machine.stop());
        HSM_CHECK(f.machine.dispatch(Event::Nested) == DispatchResult::InactiveOrBusy);
        ++observations;
        observing = false;
    };
    for (const Id id : {Id::Root, Id::Online, Id::Idle, Id::Session, Id::Recording}) {
        f.states[id].observe = probe;
    }
    f.states[Id::Idle].reaction = Reaction::go(Id::Session);

    HSM_CHECK(f.machine.start());
    published = Id::Idle;
    HSM_CHECK(f.machine.dispatch(Event::Step) == DispatchResult::Transitioned);
    published = Id::Recording;
    HSM_CHECK(f.machine.stop());
    HSM_CHECK(!f.machine.active_leaf());
    HSM_CHECK(observations == 12);
}

} // namespace

int main(int argc, char** argv) {
    return hsm_test::run(
        argc, argv,
        {HSM_TEST_CASE(start_stop_and_restart), HSM_TEST_CASE(rejects_invalid_model),
         HSM_TEST_CASE(rejects_incomplete_registry),
         HSM_TEST_CASE(leaf_can_handle_without_bubbling),
         HSM_TEST_CASE(unhandled_event_bubbles_to_root),
         HSM_TEST_CASE(parent_transition_exits_active_branch),
         HSM_TEST_CASE(composite_target_enters_default_child),
         HSM_TEST_CASE(sibling_transition_retains_common_parent),
         HSM_TEST_CASE(external_self_transition), HSM_TEST_CASE(external_composite_to_descendant),
         HSM_TEST_CASE(local_transition_retains_declaring_composite),
         HSM_TEST_CASE(local_transition_enters_nested_defaults),
         HSM_TEST_CASE(invalid_local_transitions_are_rejected),
         HSM_TEST_CASE(invalid_transition_preserves_active_path),
         HSM_TEST_CASE(root_transition_reenters_root),
         HSM_TEST_CASE(history_entry_restores_requested_depth),
         HSM_TEST_CASE(history_entry_rejects_leaf_target), HSM_TEST_CASE(shutdown_records_history),
         HSM_TEST_CASE(reentrant_operations_are_rejected)});
}
