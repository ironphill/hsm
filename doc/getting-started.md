<!-- Copyright (c) 2026 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# Getting started

Build the five-state camera recorder from the [README diagram](../README.md#quick-example). The camera starts in preview, records a clip, pauses, and returns to preview. The key design choice is where to handle `FinishClip`. Both recording and pausing belong to the same session, so the session handles that event once for both states.

You can [copy the complete program](#complete-program) and [build it](#build-and-run) with a C++17 compiler. It uses simulated events and needs no camera hardware.

## 1. Define the hierarchy

The `Id` enum assigns consecutive values starting at zero. Each value indexes a `TopologyNode` with two fields, `parent` and `initial_child`. The root has no parent, and leaves have no initial child. Use `std::nullopt` for either missing link.

| Index | State | Parent | Initial child |
|---|---|---|---|
| 0 | `On` | None | `Previewing` |
| 1 | `Previewing` | `On` | None |
| 2 | `ClipSession` | `On` | `Recording` |
| 3 | `Recording` | `ClipSession` | None |
| 4 | `Paused` | `ClipSession` | None |

The initial child determines where the machine goes when it enters a composite. Starting the machine enters `On` and then `Previewing`. A transition to `ClipSession` enters `Recording` automatically.

## 2. Handle events

The example uses one `CameraState` class and creates a separate object for each state. Its `handle()` method uses the object's ID and the incoming event to decide what to do.

| Event | State that handles it | Requested target |
|---|---|---|
| `StartClip` | `Previewing` | `ClipSession` |
| `Pause` | `Recording` | `Paused` |
| `FinishClip` | `ClipSession` | `Previewing` |

The example uses `Reaction` as a local alias for `hsm::objects::EventResult<Id>`. A handler returns `Reaction::go(target)` to request a transition. The machine validates the request and performs the transition. The caller receives the final result from `dispatch()`.

When a handler returns `Reaction::unhandled()`, the machine tries the parent, if one exists. For example, `Paused` leaves `FinishClip` unhandled. The handler on `ClipSession` requests a transition to `Previewing`, so the machine exits `Paused` and `ClipSession` and enters `Previewing`.

To consume an event without changing state or passing it to the parent, return `Reaction::handled()`.

## 3. Register the states

Pass the topology and an array of pointers to `HierarchicalMachine<Id, Event, 5>`. Both the node table and the registry must follow the order of `Id`. The machine borrows the topology and the state objects, so the example declares them before the machine and keeps them alive until it goes out of scope.

## 4. Check each transition

The program checks both the result of each dispatch and the active leaf. This catches a transition that succeeds but enters the wrong child. The final return statement calls `stop()` even if a check failed after startup.

| Call | Expected result | Active leaf afterward |
|---|---|---|
| `start()` | `true` | `Previewing` |
| `dispatch(Event::StartClip)` | `Status::Transitioned` | `Recording` |
| `dispatch(Event::Pause)` | `Status::Transitioned` | `Paused` |
| `dispatch(Event::FinishClip)` | `Status::Transitioned` | `Previewing` |
| `stop()` | `true` | None |

## Complete program

Start in the HSM repository root, where you can find [CMakeLists.txt](../CMakeLists.txt) and [include/hsm/](../include/hsm/). Create a `build` directory if needed and save this program as `build/camera.cpp`.

```cpp
#include "hsm/hierarchical_machine.hpp"

#include <array>
#include <optional>

enum class Id { On, Previewing, ClipSession, Recording, Paused };
enum class Event { StartClip, Pause, FinishClip };

using Reaction = hsm::objects::EventResult<Id>;
using Status = hsm::objects::DispatchResult;

class CameraState final : public hsm::objects::State<Id, Event> {
public:
    explicit CameraState(Id id) noexcept : id_(id) {}

    Reaction handle(const Event& event) noexcept override
    {
        if (id_ == Id::Previewing && event == Event::StartClip) {
            return Reaction::go(Id::ClipSession);
        }
        if (id_ == Id::Recording && event == Event::Pause) {
            return Reaction::go(Id::Paused);
        }
        if (id_ == Id::ClipSession && event == Event::FinishClip) {
            return Reaction::go(Id::Previewing);
        }
        return Reaction::unhandled();
    }

private:
    Id id_;
};

int main()
{
    using Node = hsm::TopologyNode<Id>;
    const hsm::Topology model{std::array{
        Node{std::nullopt, Id::Previewing},    // On
        Node{Id::On, std::nullopt},           // Previewing
        Node{Id::On, Id::Recording},         // ClipSession
        Node{Id::ClipSession, std::nullopt},  // Recording
        Node{Id::ClipSession, std::nullopt}   // Paused
    }};

    CameraState on{Id::On};
    CameraState preview{Id::Previewing};
    CameraState session{Id::ClipSession};
    CameraState recording{Id::Recording};
    CameraState paused{Id::Paused};
    hsm::objects::HierarchicalMachine<Id, Event, 5> machine{
        model, {&on, &preview, &session, &recording, &paused}
    };

    if (!machine.start()) {
        return 1;
    }
    const bool passed =
        machine.active_leaf() == Id::Previewing &&
        machine.dispatch(Event::StartClip) == Status::Transitioned &&
        machine.active_leaf() == Id::Recording &&
        machine.dispatch(Event::Pause) == Status::Transitioned &&
        machine.active_leaf() == Id::Paused &&
        machine.dispatch(Event::FinishClip) == Status::Transitioned &&
        machine.active_leaf() == Id::Previewing;
    return machine.stop() && passed ? 0 : 1;
}
```

## Build and run

The commands below compile the example directly. The compiler searches `include/` for `hsm/hierarchical_machine.hpp`. If you are upgrading an existing build, see the [1.0.0 path changes](../CHANGELOG.md#updating-an-existing-build).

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

The program itself prints nothing. The last command displays the exit code. A result of `0` means that startup, all three transitions, and shutdown passed. A result of `1` means that at least one check failed.

## Add entry and exit actions

The [full camera example](../examples/camera_hierarchical/camera_hierarchical.cpp) records the actions taken by each state. [ClipSessionState](../examples/camera_hierarchical/clip_session_state.hpp) opens the simulated clip on entry and closes it on exit. [RecordingState](../examples/camera_hierarchical/recording_state.hpp) enables frame writes on entry and suspends them on exit. Pausing therefore suspends writes while the clip stays open.

When `FinishClip` arrives during a pause, the machine closes the clip, runs the session's transition action, and enters `Previewing`. See [Library architecture](library-architecture.md#hierarchy-and-transitions) for the general exit and entry rules.

To use the library in your own application, follow the [CMake integration instructions](../README.md#integrating-the-library).
