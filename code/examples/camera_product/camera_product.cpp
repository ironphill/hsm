// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "camera_context.hpp"
#include "types.hpp"

#include "hsm/orthogonal_product.hpp"

#include <array>
#include <cstddef>
#include <iostream>
#include <optional>
#include <tuple>

namespace examples::camera_product {

using CameraProduct = hsm::OrthogonalProduct<Event, CameraContext, Capture, Storage>;
using Configuration = CameraProduct::Configuration;

// Refuse to record without storage; stop capture if the medium is removed.
hsm::RegionDecision<Capture> select_capture(Capture leaf, const Configuration& before,
                                            const Event& event, const CameraContext&) noexcept
{
    if (leaf == Capture::Previewing && event == Event::StartClip &&
        std::get<1>(before) == Storage::Ready) {
        return {true, hsm::RegionTransition<Capture>{leaf, Capture::Recording, Capture::Recording}};
    }
    if (leaf == Capture::Recording && event == Event::MediumRemoved) {
        return {true,
                hsm::RegionTransition<Capture>{leaf, Capture::Previewing, Capture::Previewing}};
    }
    const bool consumed = (leaf == Capture::Recording && event == Event::FrameReady) ||
                          (leaf == Capture::Previewing && event == Event::StorageUnavailable);
    return {consumed, std::nullopt};
}

// Select storage transitions and consume capture interruption notifications.
hsm::RegionDecision<Storage> select_storage(Storage leaf, const Configuration&, const Event& event,
                                            const CameraContext&) noexcept
{
    if (leaf == Storage::Missing && event == Event::MediumInserted) {
        return {true, hsm::RegionTransition<Storage>{leaf, Storage::Ready, Storage::Ready}};
    }
    if (leaf == Storage::Ready && event == Event::MediumRemoved) {
        return {true, hsm::RegionTransition<Storage>{leaf, Storage::Missing, Storage::Missing}};
    }
    return {leaf == Storage::Missing && event == Event::ClipInterrupted, std::nullopt};
}

// Stop accepting frames before running the transition effects.
void exit_capture(Capture leaf, const hsm::RegionTransition<Capture>*,
                  CameraContext& context) noexcept
{
    if (leaf == Capture::Recording) {
        context.log(Action::StopClipFrames);
    }
}

// Simulate capture operations and announce an interrupted clip.
void capture_effect(Capture, const Event& event, const hsm::RegionDecision<Capture>&,
                    CameraContext& context) noexcept
{
    if (event == Event::FrameReady) {
        context.log(Action::WriteClipFrame);
    } else if (event == Event::MediumRemoved) {
        context.log(Action::MarkClipInterrupted);
        context.post(Event::ClipInterrupted);
    } else if (event == Event::StorageUnavailable) {
        context.log(Action::DisableClipControl);
    }
}

// Record the capture mode that has just become active.
void enter_capture(Capture leaf, const hsm::RegionTransition<Capture>*,
                   CameraContext& context) noexcept
{
    context.log(leaf == Capture::Recording ? Action::OpenClip : Action::ShowPreview);
}

// Announce lost storage or flag an interrupted clip for recovery.
void storage_effect(Storage, const Event& event, const hsm::RegionDecision<Storage>&,
                    CameraContext& context) noexcept
{
    if (event == Event::ClipInterrupted) {
        context.log(Action::FlagClipForRecovery);
    } else if (event == Event::MediumRemoved) {
        context.post(Event::StorageUnavailable);
    }
}

// Record the storage mode that has just become active.
void enter_storage(Storage leaf, const hsm::RegionTransition<Storage>*,
                   CameraContext& context) noexcept
{
    context.log(leaf == Storage::Ready ? Action::StorageReady : Action::StorageMissing);
}

template<class Callback>
int with_machine(CameraContext& context, Callback callback)
{
    CameraProduct product{
        context,
        {Capture::Previewing, select_capture, exit_capture, capture_effect, enter_capture},
        {Storage::Missing, select_storage, nullptr, storage_effect, enter_storage}};
    return callback(product);
}

// Drain posted events in order and reject overflow or sustained event cycles.
std::optional<hsm::DispatchResult>
dispatch_with_followups(CameraProduct& product, CameraContext& context, Event event) noexcept
{
    if (context.broadcast_failed) {
        return std::nullopt;
    }
    const auto result = product.dispatch(event);
    if (result == hsm::DispatchResult::InactiveOrBusy) {
        return result;
    }
    constexpr std::size_t followup_limit = 16;
    for (std::size_t handled = 0; context.count != 0; ++handled) {
        if (context.broadcast_failed || handled == followup_limit) {
            context.broadcast_failed = true;
            return std::nullopt;
        }
        product.dispatch(context.take());
    }
    return result;
}

// Check initial, targetless, two-region, and internal broadcast steps.
int run()
{
    CameraContext context;
    return with_machine(context, [&](CameraProduct& product) {
        using Result = hsm::DispatchResult;
        if (product.dispatch(Event::StartClip) != Result::InactiveOrBusy || !product.start() ||
            product.start() ||
            product.configuration() != Configuration{Capture::Previewing, Storage::Missing} ||
            product.dispatch(Event::StartClip) != Result::Unhandled ||
            product.dispatch(Event::MediumInserted) != Result::Handled ||
            product.configuration() != Configuration{Capture::Previewing, Storage::Ready} ||
            product.dispatch(Event::StartClip) != Result::Handled ||
            product.configuration() != Configuration{Capture::Recording, Storage::Ready} ||
            product.dispatch(Event::FrameReady) != Result::Handled ||
            product.configuration() != Configuration{Capture::Recording, Storage::Ready} ||
            dispatch_with_followups(product, context, Event::MediumRemoved) != Result::Handled ||
            product.configuration() != Configuration{Capture::Previewing, Storage::Missing} ||
            !product.stop() || product.configuration() || product.stop()) {
            return 1;
        }

        constexpr std::array<Action, 11> expected{
            Action::ShowPreview,         Action::StorageMissing,
            Action::StorageReady,        Action::OpenClip,
            Action::WriteClipFrame,      Action::StopClipFrames,
            Action::MarkClipInterrupted, Action::ShowPreview,
            Action::StorageMissing,      Action::FlagClipForRecovery,
            Action::DisableClipControl};
        if (context.trace_full || context.size != expected.size()) {
            return 2;
        }
        for (std::size_t i = 0; i < expected.size(); ++i) {
            if (context.trace[i] != expected[i]) {
                return 2;
            }
            std::cout << action_name(context.trace[i]) << '\n';
        }
        return 0;
    });
}

} // namespace examples::camera_product

// Run this example's demonstration.
int main()
{
    return examples::camera_product::run();
}
