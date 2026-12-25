// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "test_support.hpp"

#include "hsm/orthogonal_product.hpp"

#include <array>
#include <cstddef>
#include <tuple>
#include <type_traits>

namespace {

enum class Capture { Idle, Recording, Root, Session };
enum class Storage { Empty, Ready };
enum class Event { Step, Nested };
enum class Region { Capture, Storage };
enum class Phase { Select, Exit, Effect, Entry };
using hsm::DispatchResult;
using hsm::RegionDecision;
using hsm::RegionTransition;

struct Context;
using Product = hsm::OrthogonalProduct<Event, Context, Capture, Storage>;
using Configuration = Product::Configuration;

constexpr Configuration defaults{Capture::Idle, Storage::Empty};
constexpr Configuration recording{Capture::Recording, Storage::Ready};
constexpr Configuration capture_only{Capture::Recording, Storage::Empty};

struct Call {
    Phase phase;
    Region region;
    Configuration configuration;
    bool transitioning = false;

    bool operator==(const Call& other) const noexcept
    {
        return phase == other.phase && region == other.region &&
               configuration == other.configuration && transitioning == other.transitioning;
    }
};

struct Context {
    mutable hsm_test::Trace<Call> trace;
    RegionDecision<Capture> capture;
    RegionDecision<Storage> storage;
    Product* product = nullptr;
    bool test_reentry = false;
    mutable bool probing = false;
    mutable std::size_t probes = 0;

    void record(const Call& call) const noexcept
    {
        trace.add(call);
        if (test_reentry) {
            HSM_CHECK(!probing);
            probing = true;
            HSM_CHECK(!product->start());
            HSM_CHECK(!product->start_from_history());
            HSM_CHECK(!product->stop());
            HSM_CHECK(!product->clear_history());
            HSM_CHECK(product->dispatch(Event::Nested) == DispatchResult::InactiveOrBusy);
            ++probes;
            probing = false;
        }
    }
};

template<class State>
constexpr Region region_id = std::is_same_v<State, Capture> ? Region::Capture : Region::Storage;

template<class State>
const RegionDecision<State>& configured_decision(const Context& context) noexcept
{
    if constexpr (std::is_same_v<State, Capture>) {
        return context.capture;
    } else {
        return context.storage;
    }
}

template<class State>
RegionDecision<State> select(State leaf, const Configuration& before,
                             const Event& event, const Context& context) noexcept
{
    HSM_CHECK(event == Event::Step);
    HSM_CHECK(std::get<State>(before) == leaf);
    HSM_CHECK(context.product->configuration() == before);
    context.record({Phase::Select, region_id<State>, before});
    return configured_decision<State>(context);
}

template<class State>
void check_transition(const RegionTransition<State>* actual, const Context& context) noexcept
{
    if (actual) {
        const auto& expected = configured_decision<State>(context).transition;
        HSM_CHECK(expected.has_value());
        HSM_CHECK(actual->declaring_source == expected->declaring_source);
        HSM_CHECK(actual->declared_target == expected->declared_target);
        HSM_CHECK(actual->next_leaf == expected->next_leaf);
        HSM_CHECK(actual->kind == expected->kind);
    }
}

template<class State>
void record_action(Phase phase, State leaf, const RegionTransition<State>* transition,
                   Context& context) noexcept
{
    const auto published = context.product->configuration();
    HSM_CHECK(published.has_value());
    HSM_CHECK(std::get<State>(*published) == leaf);
    check_transition(transition, context);
    context.record({phase, region_id<State>, *published, transition != nullptr});
}

template<class State>
void exit_region(State leaf, const RegionTransition<State>* transition, Context& context) noexcept
{
    record_action(Phase::Exit, leaf, transition, context);
}

template<class State>
void effect(State leaf, const Event& event, const RegionDecision<State>& decision,
            Context& context) noexcept
{
    HSM_CHECK(event == Event::Step);
    const auto& expected = configured_decision<State>(context);
    HSM_CHECK(decision.consumed == expected.consumed);
    HSM_CHECK(decision.transition.has_value() == expected.transition.has_value());
    record_action(Phase::Effect, leaf, decision.transition ? &*decision.transition : nullptr,
                  context);
}

template<class State>
void enter_region(State leaf, const RegionTransition<State>* transition, Context& context) noexcept
{
    record_action(Phase::Entry, leaf, transition, context);
}

struct Fixture {
    Context context;
    Product product{
        context,
        {Capture::Idle, select<Capture>, exit_region<Capture>, effect<Capture>, enter_region<Capture>},
        {Storage::Empty, select<Storage>, exit_region<Storage>, effect<Storage>, enter_region<Storage>}
    };

    Fixture() noexcept { context.product = &product; }

    void plan_both_transitions() noexcept
    {
        context.capture = {true, RegionTransition<Capture>{
            Capture::Idle, Capture::Recording, Capture::Recording}};
        context.storage = {true, RegionTransition<Storage>{
            Storage::Empty, Storage::Ready, Storage::Ready}};
    }
};

void start_stop_and_publication()
{
    Fixture f;
    HSM_CHECK(!f.product.configuration());
    HSM_CHECK(!f.product.saved_configuration());
    HSM_CHECK(!f.product.stop());
    HSM_CHECK(f.product.dispatch(Event::Step) == DispatchResult::InactiveOrBusy);
    HSM_CHECK(f.product.start());
    HSM_CHECK(f.product.configuration() == defaults);
    HSM_CHECK(!f.product.start());
    HSM_CHECK(!f.product.start_from_history());
    HSM_CHECK(f.product.stop());
    HSM_CHECK(!f.product.configuration());
    HSM_CHECK(!f.product.stop());
    HSM_CHECK(f.product.saved_configuration() == defaults);
    HSM_CHECK(f.context.trace.matches({{Phase::Entry, Region::Capture, defaults},
                                       {Phase::Entry, Region::Storage, defaults},
                                       {Phase::Exit, Region::Storage, defaults},
                                       {Phase::Exit, Region::Capture, defaults}}));
}

void all_regions_read_one_snapshot()
{
    Fixture f;
    HSM_CHECK(f.product.start());
    f.context.trace.clear();
    f.plan_both_transitions();

    HSM_CHECK(f.product.dispatch(Event::Step) == DispatchResult::Handled);
    HSM_CHECK(f.product.configuration() == recording);
    HSM_CHECK(f.context.trace.matches({{Phase::Select, Region::Capture, defaults},
                                       {Phase::Select, Region::Storage, defaults},
                                       {Phase::Exit, Region::Storage, defaults, true},
                                       {Phase::Exit, Region::Capture, defaults, true},
                                       {Phase::Effect, Region::Capture, defaults, true},
                                       {Phase::Effect, Region::Storage, defaults, true},
                                       {Phase::Entry, Region::Capture, recording, true},
                                       {Phase::Entry, Region::Storage, recording, true}}));
    HSM_CHECK(f.product.stop());
}

void one_region_changes()
{
    Fixture f;
    HSM_CHECK(f.product.start());
    f.context.trace.clear();
    f.context.capture = {true, RegionTransition<Capture>{
        Capture::Idle, Capture::Recording, Capture::Recording}};

    HSM_CHECK(f.product.dispatch(Event::Step) == DispatchResult::Handled);
    HSM_CHECK(f.product.configuration() == capture_only);
    HSM_CHECK(f.context.trace.matches({{Phase::Select, Region::Capture, defaults},
                                       {Phase::Select, Region::Storage, defaults},
                                       {Phase::Exit, Region::Capture, defaults, true},
                                       {Phase::Effect, Region::Capture, defaults, true},
                                       {Phase::Entry, Region::Capture, capture_only, true}}));
    HSM_CHECK(f.product.stop());
}

void consumed_without_transition()
{
    Fixture f;
    HSM_CHECK(f.product.start());
    f.context.trace.clear();
    f.context.storage.consumed = true;

    HSM_CHECK(f.product.dispatch(Event::Step) == DispatchResult::Handled);
    HSM_CHECK(f.product.configuration() == defaults);
    HSM_CHECK(f.context.trace.matches({{Phase::Select, Region::Capture, defaults},
                                       {Phase::Select, Region::Storage, defaults},
                                       {Phase::Effect, Region::Storage, defaults}}));
    HSM_CHECK(f.product.stop());
}

void unhandled_event_leaves_configuration_unchanged()
{
    Fixture f;
    HSM_CHECK(f.product.start());
    f.context.trace.clear();

    HSM_CHECK(f.product.dispatch(Event::Step) == DispatchResult::Unhandled);
    HSM_CHECK(f.product.configuration() == defaults);
    HSM_CHECK(f.context.trace.matches({{Phase::Select, Region::Capture, defaults},
                                       {Phase::Select, Region::Storage, defaults}}));
    HSM_CHECK(f.product.stop());
}

void transition_metadata_and_implicit_handled()
{
    Fixture f;
    HSM_CHECK(f.product.start());
    f.context.trace.clear();
    f.context.capture.transition = RegionTransition<Capture>{
        Capture::Root, Capture::Session, Capture::Recording, hsm::TransitionKind::Local};

    HSM_CHECK(f.product.dispatch(Event::Step) == DispatchResult::Handled);
    HSM_CHECK(f.product.configuration() == capture_only);
    HSM_CHECK(f.context.trace.matches({{Phase::Select, Region::Capture, defaults},
                                       {Phase::Select, Region::Storage, defaults},
                                       {Phase::Exit, Region::Capture, defaults, true},
                                       {Phase::Effect, Region::Capture, defaults, true},
                                       {Phase::Entry, Region::Capture, capture_only, true}}));
    HSM_CHECK(f.product.stop());
}

void optional_callbacks()
{
    Context context;
    Product product{context, {Capture::Idle}, {Storage::Empty}};
    HSM_CHECK(product.start());
    HSM_CHECK(product.dispatch(Event::Step) == DispatchResult::Unhandled);
    HSM_CHECK(product.configuration() == defaults);
    HSM_CHECK(product.stop());
    HSM_CHECK(context.trace.matches({}));
}

void history_falls_back_to_defaults()
{
    Fixture f;
    HSM_CHECK(!f.product.saved_configuration());
    HSM_CHECK(f.product.start_from_history());
    HSM_CHECK(f.product.configuration() == defaults);
    HSM_CHECK(!f.product.saved_configuration());
    HSM_CHECK(f.context.trace.matches({{Phase::Entry, Region::Capture, defaults},
                                       {Phase::Entry, Region::Storage, defaults}}));
    HSM_CHECK(f.product.stop());
}

void history_restores_full_tuple()
{
    Fixture f;
    HSM_CHECK(f.product.start());
    f.plan_both_transitions();
    HSM_CHECK(f.product.dispatch(Event::Step) == DispatchResult::Handled);
    HSM_CHECK(f.product.stop());
    HSM_CHECK(!f.product.configuration());
    HSM_CHECK(f.product.saved_configuration() == recording);
    f.context.trace.clear();

    HSM_CHECK(f.product.start_from_history());
    HSM_CHECK(f.product.configuration() == recording);
    HSM_CHECK(f.context.trace.matches({{Phase::Entry, Region::Capture, recording},
                                       {Phase::Entry, Region::Storage, recording}}));
    HSM_CHECK(f.product.stop());
    HSM_CHECK(f.product.start());
    HSM_CHECK(f.product.configuration() == defaults);
    HSM_CHECK(f.product.saved_configuration() == recording);
    HSM_CHECK(f.product.stop());
    HSM_CHECK(f.product.saved_configuration() == defaults);
}

void clear_history_preserves_active_configuration()
{
    Fixture f;
    HSM_CHECK(f.product.start());
    f.plan_both_transitions();
    HSM_CHECK(f.product.dispatch(Event::Step) == DispatchResult::Handled);
    HSM_CHECK(f.product.stop());
    HSM_CHECK(f.product.start_from_history());

    HSM_CHECK(f.product.clear_history());
    HSM_CHECK(!f.product.saved_configuration());
    HSM_CHECK(f.product.configuration() == recording);
    HSM_CHECK(f.product.stop());
    HSM_CHECK(f.product.saved_configuration() == recording);
    HSM_CHECK(f.product.clear_history());
    HSM_CHECK(!f.product.saved_configuration());
    HSM_CHECK(f.product.start_from_history());
    HSM_CHECK(f.product.configuration() == defaults);
    HSM_CHECK(f.product.stop());
}

void reentrant_operations_are_rejected()
{
    Fixture f;
    f.context.test_reentry = true;
    HSM_CHECK(f.product.start());
    f.plan_both_transitions();
    HSM_CHECK(f.product.dispatch(Event::Step) == DispatchResult::Handled);
    HSM_CHECK(f.product.configuration() == recording);
    HSM_CHECK(f.product.stop());
    HSM_CHECK(f.product.saved_configuration() == recording);
    HSM_CHECK(f.context.probes == 12);
}

enum class Axis { First, Second, Third };

struct RepeatedContext {
    mutable hsm_test::Trace<Axis> selections;
    hsm_test::Trace<Axis> exits;
};

using RepeatedProduct = hsm::OrthogonalProduct<Event, RepeatedContext, Axis, Axis, Axis>;
constexpr RepeatedProduct::Configuration axis_defaults{Axis::First, Axis::Second, Axis::Third};

RegionDecision<Axis> rotate(Axis leaf, const RepeatedProduct::Configuration& before,
                            const Event& event, const RepeatedContext& context) noexcept
{
    HSM_CHECK(before == axis_defaults);
    HSM_CHECK(event == Event::Step);
    constexpr std::array successors{Axis::Second, Axis::Third, Axis::First};
    const auto index = static_cast<std::size_t>(leaf);
    HSM_CHECK(index < successors.size());
    const auto next = successors[index];
    context.selections.add(leaf);
    return {true, RegionTransition<Axis>{leaf, next, next}};
}

void remember_axis_exit(Axis leaf, const RegionTransition<Axis>*, RepeatedContext& context) noexcept
{
    context.exits.add(leaf);
}

void three_regions_allow_repeated_state_types()
{
    RepeatedContext context;
    RepeatedProduct product{context, {Axis::First, rotate, remember_axis_exit},
                            {Axis::Second, rotate, remember_axis_exit},
                            {Axis::Third, rotate, remember_axis_exit}};
    HSM_CHECK(product.start());
    HSM_CHECK(product.configuration() == axis_defaults);
    HSM_CHECK(product.dispatch(Event::Step) == DispatchResult::Handled);
    HSM_CHECK(product.configuration() ==
              RepeatedProduct::Configuration{Axis::Second, Axis::Third, Axis::First});
    HSM_CHECK(context.selections.matches({Axis::First, Axis::Second, Axis::Third}));
    HSM_CHECK(context.exits.matches({Axis::Third, Axis::Second, Axis::First}));
    context.exits.clear();
    HSM_CHECK(product.stop());
    HSM_CHECK(context.exits.matches({Axis::First, Axis::Third, Axis::Second}));
}

} // namespace

int main(int argc, char** argv)
{
    return hsm_test::run(argc, argv, {
        HSM_TEST_CASE(start_stop_and_publication),
        HSM_TEST_CASE(all_regions_read_one_snapshot),
        HSM_TEST_CASE(one_region_changes),
        HSM_TEST_CASE(consumed_without_transition),
        HSM_TEST_CASE(unhandled_event_leaves_configuration_unchanged),
        HSM_TEST_CASE(transition_metadata_and_implicit_handled),
        HSM_TEST_CASE(optional_callbacks),
        HSM_TEST_CASE(history_falls_back_to_defaults),
        HSM_TEST_CASE(history_restores_full_tuple),
        HSM_TEST_CASE(clear_history_preserves_active_configuration),
        HSM_TEST_CASE(reentrant_operations_are_rejected),
        HSM_TEST_CASE(three_regions_allow_repeated_state_types)
    });
}
