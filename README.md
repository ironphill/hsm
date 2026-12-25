<!-- Copyright (c) 2026 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# Implementing Hierarchical State Machines in C++17

[HSM foundations and David Harel's original statecharts paper](doc/hsm-foundations.md)

This project contains a header-only C++17 library for flat and hierarchical state machines, a paper explaining the design, and seven runnable camera examples. The library uses fixed-size storage, needs only the C++17 standard library, and leaves event delivery and scheduling to the application.

The project addresses the control behavior of reactive systems. A composite state can own a resource or handle an event common to several substates. For example, a camera's clip session owns the encoder and output file while its active child switches between recording and paused. Both children can share the session's rule for closing the clip. Orthogonal regions extend the model to concerns that can change independently, such as capture and storage.

## Contents

- [How the library works](#how-the-library-works)
  - [Hierarchy and transitions](#hierarchy-and-transitions)
  - [History and orthogonal regions](#history-and-orthogonal-regions)
  - [Memory and execution](#memory-and-execution)
- [A minimal hierarchical camera](#a-minimal-hierarchical-camera)
- [Build and test](#build-and-test)
- [Use the library in another project](#use-the-library-in-another-project)
- [Examples](#examples)
- [Paper and license](#paper-and-license)

## How the library works

| Component | Purpose |
|---|---|
| `State<Id, Event>` and `EventResult<Id>` | The application implements `handle()` and any `on_entry()`, `on_exit()`, or `on_transition()` actions it needs. A handler returns `unhandled()`, `handled()`, or `go(target)` to report its decision. |
| `FlatMachine<Id, Event, N>` | Runs a single active state. The application supplies a state object for each enum index in a fixed-size registry of `std::reference_wrapper`s. |
| `Topology<Id, N>` | Stores and validates an exclusive state hierarchy. Each enum index identifies a node with an optional parent and an optional initial child. |
| `HierarchicalMachine<Id, Event, N>` | Runs a validated topology with one active leaf and its ancestors. It dispatches events, calculates the exit and entry paths, and invokes actions in order. |
| `History<Id, N>` | Records the last active child of each exited composite and resolves shallow or deep history entry. A hierarchical machine can use this helper when constructed with it. |
| `OrthogonalProduct<Event, Context, States...>` | Coordinates two or more regions. Each region supplies a selector and optional lifecycle and effect callbacks. The product stores one active leaf per region. |

### Hierarchy and transitions

An exclusive hierarchy has one active leaf. Its parent chain identifies every active composite. The dispatcher offers an event to the leaf and walks up the parent links while the event remains unhandled. The first state that consumes the event or requests a transition determines the outcome.

For a transition, the machine exits the descendants of the retained ancestor, starting at the active leaf. It runs the action on the state that declared the transition, then enters the destination path from top to bottom. An external transition retains the deepest common proper ancestor of the declaring state and the declared target. If there is no such ancestor, the exit and entry paths include the root. A local transition to a proper descendant retains the declaring composite. A composite target follows its initial-child links until a leaf is reached, unless the transition requests history entry.

### History and orthogonal regions

**Shallow history** restores the last active immediate child of a composite and follows that child's initial links. **Deep history** follows remembered children through the hierarchy. With no saved history, a history transition follows ordinary initial entry. The history helper can also clear one saved slot or a whole subtree.

An **orthogonal product** gives every region selector the same pre-event configuration. After selection, it runs exits in reverse region order, then runs effects for regions that consumed the event or selected a transition. It publishes the full new configuration before running entries. Effects and entries run in declaration order. The application can start and stop a product from an outer state's lifecycle actions, and can restore the product's last saved tuple with `start_from_history()`.

### Memory and execution

The core performs no heap allocation during startup, dispatch, or shutdown. State objects are supplied by the application. Registries, history slots, and region configurations have fixed capacity, and hierarchical entry uses a fixed-size local array. Firmware can budget this storage together with its stack, event queue, driver buffers, and callback costs.

Dispatch is synchronous. Call the machine from one owning event loop or task, or serialize access in the application. The application supplies any queue and controls when internally posted events are delivered. Keep borrowed state objects and any topology, history, or context alive for the machine's lifetime. Call `stop()` to run exit actions before releasing the resources those actions use.

## A minimal hierarchical camera

`StartClip` enters `ClipSession` through its default child `Recording`. `Pause` changes the active child to `Paused` while the session stays active. `FinishClip` is handled by the session and returns to `Previewing` from either child.

```mermaid
stateDiagram-v2
    state On {
        state ClipSession {
            [*] --> Recording
            Recording --> Paused: Pause
        }
        [*] --> Previewing
        Previewing --> ClipSession: StartClip
        ClipSession --> Previewing: FinishClip
    }
```

The program below checks that sequence through the public API. The node table and state registry both follow the order of `Id`.

```cpp
#include "hsm/hierarchical_machine.hpp"

#include <array>
#include <optional>

enum class Id { On, Previewing, ClipSession, Recording, Paused };
enum class Event { StartClip, Pause, FinishClip };

using Reply = hsm::objects::EventResult<Id>;
using Status = hsm::objects::DispatchResult;

class CameraState final : public hsm::objects::State<Id, Event> {
public:
    explicit CameraState(Id id) noexcept : id_(id) {}

    Reply handle(const Event& event) noexcept override
    {
        if (id_ == Id::Previewing && event == Event::StartClip) {
            return Reply::go(Id::ClipSession);
        }
        if (id_ == Id::Recording && event == Event::Pause) {
            return Reply::go(Id::Paused);
        }
        if (id_ == Id::ClipSession && event == Event::FinishClip) {
            return Reply::go(Id::Previewing);
        }
        return Reply::unhandled();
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

In the full camera example, `ClipSession` uses entry and exit actions to open and close the simulated clip. When `Paused` leaves `FinishClip` unhandled, the machine finds the handler on `ClipSession`, exits `Paused` and `ClipSession`, runs the session's transition action, and enters `Previewing`. [Hierarchical camera example](code/examples/camera_hierarchical/camera_hierarchical.cpp)

## Build and test

The build requires CMake 3.20 or later and a C++17 toolchain. On Linux with a single-configuration generator, run these commands from the repository root.

```sh
cmake -S code -B code/build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build code/build/debug
ctest --test-dir code/build/debug --output-on-failure
```

On Windows with Visual Studio 2019 and the v142 C++ tools, use the provided presets.

```powershell
cd code
cmake --preset vs2019
cmake --build --preset vs2019-debug
ctest --preset vs2019-debug
```

Use `vs2019-release` for the build and test commands to exercise Release. CTest runs the seven example programs and the library test suites. The `hsm-unit` label selects the library tests, which cover topology validation, event results, lifecycle order, history, and orthogonal dispatch. The test README explains every case and how to run it individually. [Test README](code/tests/README.md)

GitHub Actions runs CTest on Windows and Ubuntu in Debug and Release for pushes and pull requests. [CI workflow](.github/workflows/ci.yml)

## Use the library in another project

Add `code/lib` from this repository as a CMake subdirectory and link its interface target. For example, if the repository is available at `third_party/hsm`, use the following in your application.

```cmake
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(third_party/hsm/code/lib hsm-build)
add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE hsm::hsm)
```

The headers are under `code/lib/hsm/`. For a build without CMake, add `code/lib` to the compiler's include path, compile in C++17 mode, and include the relevant `hsm/*.hpp` headers.

## Examples

| Program | Demonstrates |
|---|---|
| [`camera_flat`](code/examples/camera_flat) | Previewing and recording in a two-state machine, including frame handling and clip entry and exit. |
| [`camera_hierarchical`](code/examples/camera_hierarchical) | Recording and pausing inside a clip session with a parent-owned finish transition. |
| [`camera_hierarchical_history`](code/examples/camera_hierarchical_history) | Ordinary, shallow, and deep reentry after the camera powers off while paused. |
| [`camera_clip`](code/examples/camera_clip) | A table-driven recorder with preparation, frame handling, pause, and fault recovery. |
| [`camera_product`](code/examples/camera_product) | Coordinated capture and storage transitions and an application-owned queue for internal events. |
| [`camera_hierarchical_product`](code/examples/camera_hierarchical_product) | An outer power and standby hierarchy that starts and stops an orthogonal capture and storage product. |
| [`camera_history`](code/examples/camera_history) | History fallback and clearing in an exclusive hierarchy, and restoration of an orthogonal product's full tuple. |

The examples use simulated actions. They can run on a desktop and check their resulting state configurations or action traces through CTest.

## Paper and license

The paper explains statechart semantics, exit and entry path computation, the camera examples, and storage and execution costs for embedded use. [LaTeX source](paper/single_active_leaf_hsm.tex)

To build the PDF, run `latexmk -pdf single_active_leaf_hsm.tex` from `paper/` with a LaTeX installation that includes TikZ. The source also uses `float`, `geometry`, `hyperref`, and `url`.

The project is released under the MIT License. [LICENSE](LICENSE)
