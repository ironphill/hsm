// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

namespace hsm {

enum class HistoryEntry { Initial, Shallow, Deep };
enum class HistoryScope { ThisState, Subtree };

} // namespace hsm
