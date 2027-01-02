// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

namespace hsm {

// Selects how history entry restores a state with children.
enum class HistoryEntry {
    // Enters the state using its explicitly selected initial path.
    Initial,
    // Restores the direct saved child but enters it initially.
    Shallow,
    // Restores the saved child and its deeper saved configuration.
    Deep
};

// Selects whether history operations affect one state or its complete subtree.
enum class HistoryScope {
    // Clears history for the selected state only.
    ThisState,
    // Clears history throughout the selected state's subtree.
    Subtree
};

} // namespace hsm
