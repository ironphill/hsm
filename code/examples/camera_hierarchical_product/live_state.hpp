// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "product.hpp"
#include "types.hpp"

namespace examples::camera_hierarchical_product {

class LiveState final : public State {
public:
    // Associate the AND state with the application-owned product.
    explicit LiveState(Product& product) noexcept : product_(product) {}

    LiveState(const LiveState&) = default;
    LiveState(LiveState&&) = default;
    LiveState& operator=(const LiveState&) = delete;
    LiveState& operator=(LiveState&&) = delete;
    ~LiveState() override = default;

    // Enter Live with both regions in their default states.
    void on_entry() noexcept override { healthy_ = product_.start() && healthy_; }

    // Stop both regions before the outer machine exits any ancestor.
    void on_exit() noexcept override { healthy_ = product_.stop() && healthy_; }

    // Leave Live on Sleep and offer other events to the active regions.
    Reply handle(const Event& event) noexcept override
    {
        if (event == Event::Sleep) {
            return Reply::go(Id::Standby);
        }
        const auto result = product_.dispatch(event);
        healthy_ = healthy_ && result != hsm::DispatchResult::InactiveOrBusy;
        return result == hsm::DispatchResult::Handled ? Reply::handled() : Reply::unhandled();
    }

    // Report whether the product stayed synchronized with the outer state.
    bool healthy() const noexcept { return healthy_; }

private:
    Product& product_;
    bool healthy_ = true;
};

} // namespace examples::camera_hierarchical_product
