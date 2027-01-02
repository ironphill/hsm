// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "types.hpp"
namespace camera {
class Region final : public Node {
public:
    Region(const char* enter, const char* leave) : _enter(enter), _exit_label(leave) {}

private:
    void on_entry() noexcept override { std::puts(_enter); }
    void on_exit() noexcept override { std::puts(_exit_label); }
    const char* _enter;
    const char* _exit_label;
};
} // namespace camera
