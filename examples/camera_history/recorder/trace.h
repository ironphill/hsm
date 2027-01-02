// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace recorder {

enum class Action : unsigned char {
    None,
    ShowPreview,
    OpenClip,
    CloseClip,
    WriteFrame,
    EnableFrameWrites,
    SuspendFrameWrites,
    ShowPaused,
    FinishClip,
    PowerOn,
    PowerDown
};

class Trace {
public:
    Trace() = default;
    Trace(const Trace&) = default;
    Trace(Trace&&) = default;
    Trace& operator=(const Trace&) = default;
    Trace& operator=(Trace&&) = default;
    ~Trace() = default;

    // Save a simulated action in fixed-capacity storage.
    void add(Action action) noexcept;

    // Print the checked actions for this demonstration.
    void print(std::string_view title) const;

private:
    std::array<Action, 32> _actions{};
    std::size_t _size = 0;
};

} // namespace recorder
