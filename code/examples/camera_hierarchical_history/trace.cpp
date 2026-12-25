// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "trace.h"

#include <algorithm>
#include <iostream>

namespace examples::camera_hierarchical_history {

namespace {

// Translate a stored action to its display label.
const char* action_name(Action action) noexcept {
    switch (action) {
    case Action::None:
        return "";
    case Action::ShowPreview:
        return "Show preview";
    case Action::OpenClip:
        return "Open file and start encoder";
    case Action::CloseClip:
        return "Stop encoder and close file";
    case Action::WriteFrame:
        return "Write frame";
    case Action::EnableFrameWrites:
        return "Enable frame writes";
    case Action::SuspendFrameWrites:
        return "Suspend frame writes";
    case Action::ShowPaused:
        return "Show paused indicator";
    case Action::FinishClip:
        return "Finish clip";
    case Action::PowerOn:
        return "Power on";
    case Action::PowerDown:
        return "Power down";
    }
    return "Unknown action";
}

} // namespace

void Trace::add(Action action) noexcept {
    if (action == Action::None) {
        return;
    }
    if (size_ == actions_.size()) {
        overflow_ = true;
        return;
    }
    actions_[size_++] = action;
}

bool Trace::matches(std::initializer_list<Action> expected) const noexcept {
    return !overflow_ && size_ == expected.size() &&
           std::equal(expected.begin(), expected.end(), actions_.begin());
}

void Trace::clear() noexcept {
    size_ = 0;
    overflow_ = false;
}

void Trace::print(std::string_view title) const {
    std::cout << title << '\n';
    for (std::size_t i = 0; i < size_; ++i) {
        std::cout << "  " << action_name(actions_[i]) << '\n';
    }
}

} // namespace examples::camera_hierarchical_history
