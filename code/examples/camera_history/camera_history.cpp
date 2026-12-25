// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "context.hpp"

#include "hsm/history.hpp"
#include "hsm/orthogonal_product.hpp"

#include <array>
#include <iostream>
#include <optional>

namespace examples::camera_history {

enum class Camera { Root, Off, On, Preview, Clip, Recording, Paused, Count };
enum class Capture { Previewing, Recording };
enum class Storage { Missing, Ready };
enum class Event { MediumInserted, Begin, Finish };
using hsm::HistoryEntry;
using hsm::HistoryScope;
using Product = hsm::OrthogonalProduct<Event, Context, Capture, Storage>;
using CameraNode = hsm::HistoryNode<Camera>;

// Change capture on Begin and Finish.
hsm::RegionDecision<Capture> select_capture(
    Capture active, const Product::Configuration&, const Event& event,
    const Context&) noexcept
{
    if (event != Event::Begin && event != Event::Finish) {
        return {};
    }
    const auto target = event == Event::Begin ? Capture::Recording : Capture::Previewing;
    if (target == active) {
        return {};
    }
    return {true, hsm::RegionTransition<Capture>{active, target, target}};
}

// Put the storage region into Ready when a medium is inserted.
hsm::RegionDecision<Storage> select_storage(
    Storage active, const Product::Configuration&, const Event& event,
    const Context&) noexcept
{
    if (active == Storage::Missing && event == Event::MediumInserted) {
        return {true, hsm::RegionTransition<Storage>{active, Storage::Ready, Storage::Ready}};
    }
    return {};
}

template<class Callback>
bool with_machine(Context& context, Callback callback)
{
    Product product{context, {Capture::Previewing, select_capture},
                    {Storage::Missing, select_storage}};
    return callback(product);
}

// Exercise ordinary entry, H, H*, fallback and history clearing.
bool test_exclusive_history()
{
    const std::array<CameraNode, static_cast<std::size_t>(Camera::Count)> nodes{{
        {std::nullopt, Camera::Off},
        {Camera::Root, std::nullopt},
        {Camera::Root, Camera::Preview},
        {Camera::On, std::nullopt},
        {Camera::On, Camera::Recording},
        {Camera::Clip, std::nullopt},
        {Camera::Clip, std::nullopt}
    }};
    hsm::History history{nodes};
    if (!history.valid() ||
        history.resolve(Camera::On, HistoryEntry::Deep) != Camera::Preview ||
        history.resolve(Camera::On, HistoryEntry::Shallow, Camera::Paused) != Camera::Paused ||
        // A sibling transition retains Clip and leaves its history unchanged.
        !history.record_exits(Camera::Recording, Camera::Clip) ||
        history.resolve(Camera::Clip, HistoryEntry::Deep) != Camera::Recording ||
        // Leaving On saves both On -> Clip and Clip -> Paused.
        !history.record_exits(Camera::Paused, Camera::Root) ||
        history.resolve(Camera::On, HistoryEntry::Initial) != Camera::Preview ||
        history.resolve(Camera::On, HistoryEntry::Shallow) != Camera::Recording ||
        history.resolve(Camera::On, HistoryEntry::Deep) != Camera::Paused ||
        history.record_exits(Camera::Paused, Camera::Off) ||
        history.resolve(Camera::On, HistoryEntry::Deep) != Camera::Paused ||
        history.resolve(Camera::On, HistoryEntry::Shallow, Camera::Off)) {
        return false;
    }

    // Clearing the outer slot preserves the separately addressable inner slot.
    return history.clear(Camera::On) &&
           history.resolve(Camera::On, HistoryEntry::Deep) == Camera::Preview &&
           history.resolve(Camera::Clip, HistoryEntry::Deep) == Camera::Paused &&
           history.record_exits(Camera::Paused, Camera::Root) &&
           history.clear(Camera::On, HistoryScope::Subtree) &&
           history.resolve(Camera::On, HistoryEntry::Deep) == Camera::Preview &&
           history.resolve(Camera::Clip, HistoryEntry::Deep) == Camera::Recording;
}

// Restore all region leaves on history entry, then compare with default entry.
bool test_product_history()
{
    Context context;
    return with_machine(context, [](Product& product) {
        using Result = hsm::DispatchResult;
        const Product::Configuration initial{Capture::Previewing, Storage::Missing};
        const Product::Configuration ready{Capture::Previewing, Storage::Ready};
        const Product::Configuration saved{Capture::Recording, Storage::Ready};

        return !product.saved_configuration() &&
               product.start_from_history() &&
               product.configuration() == initial &&
               product.dispatch(Event::MediumInserted) == Result::Handled &&
               product.configuration() == ready &&
               product.dispatch(Event::Begin) == Result::Handled &&
               product.configuration() == saved &&
               product.stop() && !product.configuration() &&
               product.saved_configuration() == saved &&
               product.start_from_history() && product.configuration() == saved &&
               product.stop() && product.start() && product.configuration() == initial &&
               product.stop() && product.clear_history() &&
               !product.saved_configuration() &&
               product.start_from_history() && product.configuration() == initial &&
               product.stop();
    });
}

// Return a failure code if either history demonstration fails.
int run()
{
    if (!test_exclusive_history() || !test_product_history()) {
        return 1;
    }
    std::cout << "Normal entry: Preview\n"
              << "Shallow history (H): Clip / Recording\n"
              << "Deep history (H*): Clip / Paused\n"
              << "Orthogonal deep history: (Recording, Ready)\n";
    return 0;
}

} // namespace examples::camera_history

// Run this example's demonstration.
int main()
{
    return examples::camera_history::run();
}
