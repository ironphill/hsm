// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include <string_view>

namespace examples::camera_clip {

struct StateActions {
    StateActions() = default;
    StateActions(const StateActions&) = default;
    StateActions(StateActions&&) = default;
    StateActions& operator=(const StateActions&) = default;
    StateActions& operator=(StateActions&&) = default;
    ~StateActions() = default;

    std::string_view entry = "";
    std::string_view exit = "";
};

} // namespace examples::camera_clip
