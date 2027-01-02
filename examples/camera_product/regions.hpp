// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "missing.hpp"
#include "preview.hpp"
#include "ready.hpp"
#include "recording.hpp"

namespace camera {
struct Regions {
    Context context;
    Ready ready{context};
    Missing missing{context, ready};
    Preview preview{context, ready};
    Recording recording{context, preview};

    bool attach(Node& live, Node& capture, Node& storage) {
        preview.record_to(recording);
        ready.removal_target(missing);
        context.queue.reset();
        return live.add_child(capture) && live.add_child(storage) && capture.add_child(preview) &&
               capture.add_child(recording) && capture.set_initial(preview) &&
               storage.add_child(missing) && storage.add_child(ready) &&
               storage.set_initial(missing);
    }
};
} // namespace camera
