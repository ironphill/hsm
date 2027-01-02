// Copyright (c) 2027 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include <hsm/tree/state.hpp>

namespace pattern {
enum class Bit { Zero, One };
using Node = hsm::tree::State<Bit>;
using Result = hsm::tree::DispatchResult;
} // namespace pattern
