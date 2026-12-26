// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"

#include <optional>
#include <string_view>

namespace examples::camera_clip {

struct Rule {
    Rule() = default;
    Rule(const Rule&) = default;
    Rule(Rule&&) = default;
    Rule& operator=(const Rule&) = default;
    Rule& operator=(Rule&&) = default;
    ~Rule() = default;

    S source;
    E event;
    std::optional<S> target;
    std::string_view action = "";
};

} // namespace examples::camera_clip
