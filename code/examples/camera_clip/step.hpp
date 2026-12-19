// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"

namespace examples::camera_clip {

struct Step {
    Step() = default;
    Step(const Step&) = default;
    Step(Step&&) = default;
    Step& operator=(const Step&) = default;
    Step& operator=(Step&&) = default;
    ~Step() = default;

    E event;
    Status result;
    S leaf;
};

} // namespace examples::camera_clip
