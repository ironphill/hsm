// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"

#include <array>
#include <cstddef>

namespace examples::camera_product {

struct CameraContext {
    CameraContext() = default;
    CameraContext(const CameraContext&) = default;
    CameraContext(CameraContext&&) = default;
    CameraContext& operator=(const CameraContext&) = default;
    CameraContext& operator=(CameraContext&&) = default;
    ~CameraContext() = default;

    std::array<Action, 16> trace{};
    std::size_t size = 0;
    bool trace_full = false;

    std::array<Event, 4> posted{};
    std::size_t first = 0;
    std::size_t count = 0;
    bool broadcast_failed = false;

    // Record the simulated action without writing past the trace buffer.
    void log(Action operation) noexcept;

    // Append an internal event and report overflow to the dispatcher.
    void post(Event event) noexcept;

    // Remove the oldest posted event. The caller checks that one exists.
    Event take() noexcept;
};

} // namespace examples::camera_product
