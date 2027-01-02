// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "clip.hpp"
#include "paused.hpp"
#include "preview.hpp"
#include "recording.hpp"

namespace recorder {
// The same subtree can run under a plain root, a powered state or a parallel region.
struct Session {
    explicit Session(Trace& trace)
        : clip(trace), preview(trace, clip), paused(trace), recording(trace, paused) {}
    Clip clip;
    Preview preview;
    Paused paused;
    Recording recording;

    bool attach(Node& parent) {
        clip.finish_at(preview);
        paused.resume_to(recording);
        return parent.add_child(preview) && parent.add_child(clip) && parent.set_initial(preview) &&
               clip.add_child(recording) && clip.add_child(paused) && clip.set_initial(recording);
    }
};
} // namespace recorder
