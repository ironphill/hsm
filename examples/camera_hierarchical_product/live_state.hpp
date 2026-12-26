// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "product.hpp"
#include "types.hpp"

namespace examples::camera_hierarchical_product {

class LiveState final : public State {
public:
    // Associate the AND state with the application-owned product.
    explicit LiveState(Product& product) noexcept : _product(product) {}

    LiveState(const LiveState&) = default;
    LiveState(LiveState&&) = default;
    LiveState& operator=(const LiveState&) = delete;
    LiveState& operator=(LiveState&&) = delete;
    ~LiveState() override = default;

    // Enter Live with both regions in their default states.
    void on_entry() noexcept override { _healthy = _product.start() && _healthy; }

    // Stop both regions before the outer machine exits any ancestor.
    void on_exit() noexcept override { _healthy = _product.stop() && _healthy; }

    // Leave Live on Sleep and offer other events to the active regions.
    Reaction handle(const Event& event) noexcept override {
        if (event == Event::Sleep) {
            return Reaction::go(Id::Standby);
        }
        const auto result = _product.dispatch(event);
        _healthy = _healthy && result != hsm::DispatchResult::InactiveOrBusy;
        return result == hsm::DispatchResult::Handled ? Reaction::handled() : Reaction::unhandled();
    }

    // Report whether the product stayed synchronized with the outer state.
    bool healthy() const noexcept { return _healthy; }

private:
    Product& _product;
    bool _healthy = true;
};

} // namespace examples::camera_hierarchical_product
