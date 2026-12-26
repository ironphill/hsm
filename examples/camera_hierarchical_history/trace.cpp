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
    if (_size == _actions.size()) {
        _overflow = true;
        return;
    }
    _actions[_size++] = action;
}

bool Trace::matches(std::initializer_list<Action> expected) const noexcept {
    return !_overflow && _size == expected.size() &&
           std::equal(expected.begin(), expected.end(), _actions.begin());
}

void Trace::clear() noexcept {
    _size = 0;
    _overflow = false;
}

void Trace::print(std::string_view title) const {
    std::cout << title << '\n';
    for (std::size_t i = 0; i < _size; ++i) {
        std::cout << "  " << action_name(_actions[i]) << '\n';
    }
}

} // namespace examples::camera_hierarchical_history
