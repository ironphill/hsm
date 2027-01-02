// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "power_cycle.hpp"
namespace recorder {
bool restore(Event mode, std::string_view title) {
    Camera camera;
    if (!camera.prepare() || !camera.root.start())
        return false;
    bool ok = camera.pause_and_power_down() &&
              camera.trace.matches({Action::PowerOn, Action::ShowPreview, Action::OpenClip,
                                    Action::EnableFrameWrites, Action::SuspendFrameWrites,
                                    Action::ShowPaused, Action::CloseClip, Action::PowerDown});
    camera.trace.clear();
    const auto& expected =
        mode == Event::ResumeDeep      ? static_cast<const Node&>(camera.session.paused)
        : mode == Event::ResumeShallow ? static_cast<const Node&>(camera.session.recording)
                                       : static_cast<const Node&>(camera.session.preview);
    ok = ok && camera.root.dispatch(mode) == Result::Transitioned && expected.is_active();
    if (ok)
        camera.trace.print(title);
    return camera.root.stop() && ok;
}
} // namespace recorder

int main() {
    using namespace recorder;
    return restore(Event::PowerOn, "Normal return") &&
                   restore(Event::ResumeShallow, "Shallow history") &&
                   restore(Event::ResumeDeep, "Deep history")
               ? 0
               : 1;
}
