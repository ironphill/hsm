// Copyright (c) 2027 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "../idle.hpp"
#include "../one.hpp"
#include "one_zero.hpp"

namespace pattern::mealy {
class Detector {
public:
    bool prepare() {
        _one.on_zero(_one_zero);
        return _root.add_child(_idle) && _root.add_child(_one) && _root.add_child(_one_zero) &&
               _root.set_initial(_idle) && _root.prepare();
    }

    bool start() noexcept {
        _one_zero.clear_pulse();
        return _root.start();
    }
    bool stop() noexcept { return _root.stop(); }

    Result push(Bit bit) noexcept {
        _one_zero.clear_pulse();
        return _root.dispatch(bit);
    }

    bool output() const noexcept { return _one_zero.pulse(); }

    const char* state() const noexcept {
        if (_idle.is_active())
            return "Idle";
        if (_one.is_active())
            return "One";
        if (_one_zero.is_active())
            return "OneZero";
        return "Stopped";
    }

private:
    Node _root;
    One _one;
    Idle _idle{_one};
    OneZero _one_zero{_idle, _one};
};
} // namespace pattern::mealy
