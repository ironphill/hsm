// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"

namespace examples::camera_hierarchical_history {

class RootState final : public hsm::objects::State<Id, Event> {
public:
    RootState() = default;
    RootState(const RootState&) = default;
    RootState(RootState&&) = default;
    RootState& operator=(const RootState&) = default;
    RootState& operator=(RootState&&) = default;
    ~RootState() override = default;

    // The structural root leaves application events unhandled.
    Reaction handle(const Event&) noexcept override { return {}; }
};

} // namespace examples::camera_hierarchical_history
