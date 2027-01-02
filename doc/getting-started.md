<!-- Copyright (c) 2026 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# Getting started

## Build the same camera as a tree

The [state class](../include/hsm/tree/state.hpp) provides the same registration and dispatch calls for flat, nested and parallel states. Its child vectors and root workspace allocate during setup. Keep the state objects at stable addresses through shutdown.

The complete program below uses the same five states as the [README diagram](../README.md#quick-example). The camera begins in preview. Starting a clip enters the clip session and its default child, recording. A pause changes only the child. Finishing from the paused state uses the session's handler.

```cpp
#include <hsm/tree/state.hpp>

enum class Event { StartClip, Pause, FinishClip };
using Node = hsm::tree::State<Event>;
using Result = hsm::tree::DispatchResult;

// This example needs one transition per responding state.
class RespondTo final : public Node {
public:
    explicit RespondTo(Event trigger) : _trigger(trigger) {}

    void target(const Node& state) { _target = &state; }

private:
    Reaction handle(const Event& event) const noexcept override {
        if (_target && event == _trigger) {
            return Reaction::go(*_target);
        }
        return Reaction::unhandled();
    }

    Event _trigger;
    const Node* _target = nullptr;
};

int main() {
    Node camera, paused;
    RespondTo preview{Event::StartClip};
    RespondTo recording{Event::Pause};
    RespondTo session{Event::FinishClip};
    preview.target(session);
    recording.target(paused);
    session.target(preview);

    if (!camera.add_child(preview) || !camera.add_child(session) ||
        !camera.set_initial(preview) || !session.add_child(recording) ||
        !session.add_child(paused) || !session.set_initial(recording)) {
        return 1;
    }
    const auto validation = camera.prepare();
    if (!validation || !camera.start()) {
        return 2;
    }
    const bool ok =
        preview.is_active() &&
        camera.dispatch(Event::StartClip) == Result::Transitioned &&
        camera.active_child() == &session && recording.is_active() &&
        camera.dispatch(Event::Pause) == Result::Transitioned &&
        paused.is_active() && session.is_active() &&
        camera.dispatch(Event::FinishClip) == Result::Transitioned &&
        preview.is_active() && !session.is_active();
    return camera.stop() && ok ? 0 : 3;
}
```

Follow [Build and run](#build-and-run) to try it. On a preparation error, inspect `validation.error` and `validation.node` before fixing the links. Successful preparation freezes them.

For entry and exit actions, see the [session state](../examples/camera_hierarchical/clip.hpp). Put frame writes in [on_handled()](../examples/camera_hierarchical/recording.hpp). Selection must leave the application context unchanged because another region may still need it to decide how to respond.

To run capture and storage simultaneously, construct `Node live{hsm::tree::Composition::Parallel}` and add both region roots as children before preparation. Each region chooses its own initial child. Only the outermost root dispatches events. See the [parallel camera](../examples/camera_product/camera_product.cpp) and [tree execution rules](library-architecture.md#state-tree).

## Build and run

Create the `build` directory if needed and save the complete program as `build/camera.cpp`. The compiler uses `include/` to locate `hsm/tree/state.hpp`.

On Linux, run these commands from the repository root.

```sh
c++ -std=c++17 -Iinclude build/camera.cpp -o build/camera
./build/camera
echo $?
```

On Windows, open a Developer PowerShell for Visual Studio in the repository root.

```powershell
cl /nologo /std:c++17 /EHsc /Iinclude /Fobuild\camera.obj /Febuild\camera.exe build\camera.cpp
.\build\camera.exe
$LASTEXITCODE
```

The program runs silently. Zero means all checks passed. A result of `1` indicates a registration error, `2` a preparation or startup error and `3` an unexpected configuration, dispatch result or shutdown failure.

## Follow the actions

Run the [hierarchical camera](../examples/camera_hierarchical/camera_hierarchical.cpp) with `ctest --test-dir build/debug -R '^camera_hierarchical$' -V` after the [Debug build](../README.md#build-and-test). Pausing suspends frame writes. Finishing the clip closes the file, runs the session's transition action and enters preview. Compare the output with its [expected trace](../tests/traces/camera_hierarchical.txt).

To use the library in your own application, follow the [CMake integration instructions](../README.md#integrating-the-library).
