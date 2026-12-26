// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "live_state.hpp"
#include "off_state.hpp"
#include "powered_state.hpp"
#include "product.hpp"
#include "root_state.hpp"
#include "standby_state.hpp"
#include "trace.h"
#include "types.hpp"

#include <array>
#include <optional>
#include <tuple>

namespace examples::camera_hierarchical_product {

using Machine = hsm::objects::HierarchicalMachine<Id, Event, 5>;

// Start recording when storage is ready and return to preview if it is removed.
hsm::RegionDecision<Capture> select_capture(Capture active, const Configuration& before,
                                            const Event& event, const Trace&) noexcept {
    if (active == Capture::Previewing && event == Event::StartClip &&
        std::get<Storage>(before) == Storage::Ready) {
        return {true,
                hsm::RegionTransition<Capture>{active, Capture::Recording, Capture::Recording}};
    }
    if (active == Capture::Recording && event == Event::MediumRemoved) {
        return {true,
                hsm::RegionTransition<Capture>{active, Capture::Previewing, Capture::Previewing}};
    }
    return {};
}

// Track insertion and removal of the storage medium.
hsm::RegionDecision<Storage> select_storage(Storage active, const Configuration&,
                                            const Event& event, const Trace&) noexcept {
    if (active == Storage::Missing && event == Event::MediumInserted) {
        return {true, hsm::RegionTransition<Storage>{active, Storage::Ready, Storage::Ready}};
    }
    if (active == Storage::Ready && event == Event::MediumRemoved) {
        return {true, hsm::RegionTransition<Storage>{active, Storage::Missing, Storage::Missing}};
    }
    return {};
}

// Log capture startup when the outer machine enters Live.
void enter_capture(Capture, const hsm::RegionTransition<Capture>* transition,
                   Trace& trace) noexcept {
    if (!transition) {
        trace.add(Action::EnterCapture);
    }
}

// Log storage startup when the outer machine enters Live.
void enter_storage(Storage, const hsm::RegionTransition<Storage>* transition,
                   Trace& trace) noexcept {
    if (!transition) {
        trace.add(Action::EnterStorage);
    }
}

// Log capture shutdown when the outer machine exits Live.
void exit_capture(Capture, const hsm::RegionTransition<Capture>* transition,
                  Trace& trace) noexcept {
    if (!transition) {
        trace.add(Action::ExitCapture);
    }
}

// Log storage shutdown when the outer machine exits Live.
void exit_storage(Storage, const hsm::RegionTransition<Storage>* transition,
                  Trace& trace) noexcept {
    if (!transition) {
        trace.add(Action::ExitStorage);
    }
}

template<class Callback>
int with_machine(Trace& trace, Callback callback) {
    Product product{trace,
                    {Capture::Previewing, select_capture, exit_capture, nullptr, enter_capture},
                    {Storage::Missing, select_storage, exit_storage, nullptr, enter_storage}};
    RootState camera;
    OffState off;
    PoweredState powered{trace};
    LiveState live{product};
    StandbyState standby;
    static const hsm::Topology<Id, 5> model{std::array{
        Node{std::nullopt, Id::Off},     // Camera
        Node{Id::Camera, std::nullopt},  // Off
        Node{Id::Camera, Id::Live},      // Powered
        Node{Id::Powered, std::nullopt}, // Live
        Node{Id::Powered, std::nullopt}  // Standby
    }};
    Machine machine{model, {&camera, &off, &powered, &live, &standby}};
    return callback(machine, product, live);
}

// Check independent region transitions, their joint update, and outer lifecycle order.
int run() {
    Trace trace;
    return with_machine(trace, [&](Machine& machine, Product& product, LiveState& live) {
        const Configuration defaults{Capture::Previewing, Storage::Missing};
        const Configuration ready{Capture::Previewing, Storage::Ready};
        const Configuration recording{Capture::Recording, Storage::Ready};
        const bool passed =
            machine.start() && machine.active_leaf() == Id::Off && !product.configuration() &&
            machine.dispatch(Event::PowerOn) == Status::Transitioned &&
            machine.active_leaf() == Id::Live && product.configuration() == defaults &&
            machine.dispatch(Event::StartClip) == Status::Unhandled &&
            machine.dispatch(Event::MediumInserted) == Status::Handled &&
            product.configuration() == ready &&
            machine.dispatch(Event::StartClip) == Status::Handled &&
            product.configuration() == recording &&
            machine.dispatch(Event::MediumRemoved) == Status::Handled &&
            product.configuration() == defaults &&
            machine.dispatch(Event::MediumInserted) == Status::Handled &&
            machine.dispatch(Event::StartClip) == Status::Handled &&
            product.configuration() == recording &&
            machine.dispatch(Event::Sleep) == Status::Transitioned &&
            machine.active_leaf() == Id::Standby && !product.configuration() &&
            machine.dispatch(Event::StartClip) == Status::Unhandled &&
            machine.dispatch(Event::Wake) == Status::Transitioned &&
            machine.active_leaf() == Id::Live && product.configuration() == defaults &&
            machine.dispatch(Event::PowerOff) == Status::Transitioned &&
            machine.active_leaf() == Id::Off && !product.configuration();

        const bool stopped = machine.stop();
        if (!passed || !stopped || !live.healthy() ||
            !trace.matches({Action::PowerOn, Action::EnterCapture, Action::EnterStorage,
                            Action::ExitStorage, Action::ExitCapture, Action::EnterCapture,
                            Action::EnterStorage, Action::ExitStorage, Action::ExitCapture,
                            Action::PowerDown})) {
            return 1;
        }
        trace.print("Hierarchical camera with orthogonal capture and storage");
        return 0;
    });
}

} // namespace examples::camera_hierarchical_product

// Run this example's demonstration.
int main() {
    return examples::camera_hierarchical_product::run();
}
