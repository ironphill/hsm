// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "off.hpp"
#include "on.hpp"
#include "session.hpp"
namespace recorder {
struct Camera {
    Trace trace;
    Node root;
    Off off;
    On on{trace, off};
    Session session{trace};

    bool prepare() {
        off.power_up_to(on);
        return root.add_child(off) && root.add_child(on) && root.set_initial(off) &&
               session.attach(on) && root.prepare();
    }

    bool pause_and_power_down() {
        return root.dispatch(Event::ResumeDeep) == Result::Transitioned &&
               session.preview.is_active() &&
               root.dispatch(Event::StartClip) == Result::Transitioned &&
               root.dispatch(Event::Pause) == Result::Transitioned && session.paused.is_active() &&
               root.dispatch(Event::PowerOff) == Result::Transitioned && off.is_active();
    }
};
} // namespace recorder
