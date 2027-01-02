// Copyright (c) 2027 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "../idle.hpp"
#include "../one.hpp"
#include "detected.hpp"
#include "one_zero.hpp"

namespace pattern::moore {
class Detector {
public:
    bool prepare() {
        _one.on_zero(_one_zero);
        _detected.on_zero(_one_zero);
        return _root.add_child(_idle) && _root.add_child(_one) && _root.add_child(_one_zero) &&
               _root.add_child(_detected) && _root.set_initial(_idle) && _root.prepare();
    }

    bool start() noexcept { return _root.start(); }
    bool stop() noexcept { return _root.stop(); }

    Result push(Bit bit) noexcept { return _root.dispatch(bit); }

    bool output() const noexcept { return _detected.is_active(); }

    const char* state() const noexcept {
        if (_idle.is_active())
            return "Idle";
        if (_one.is_active())
            return "One";
        if (_one_zero.is_active())
            return "OneZero";
        if (_detected.is_active())
            return "Detected";
        return "Stopped";
    }

private:
    Node _root;
    One _one;
    Idle _idle{_one};
    Detected _detected{_one};
    OneZero _one_zero{_idle, _detected};
};
} // namespace pattern::moore
