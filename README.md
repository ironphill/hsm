<!-- Copyright (c) 2026 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# Implementing Hierarchical State Machines in C++17

[![C++ tests](https://github.com/ironphill/hsm/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/ironphill/hsm/actions/workflows/ci.yml)
[![Code coverage](https://codecov.io/gh/ironphill/hsm/branch/master/graph/badge.svg)](https://app.codecov.io/gh/ironphill/hsm)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

HSM is a header-only C++17 library for building statecharts with one class, [`hsm::tree::State<Event>`](include/hsm/tree/state.hpp). An exclusive state selects one child. A parallel state activates all its children. A state without children is a leaf. The root handles startup, dispatch and shutdown.

**HSM 2.0.0** | [Getting started](doc/getting-started.md) | [Design and measurements](doc/simplified-tree-design.md) | [Migrating from 1.0.0](CHANGELOG.md#migrating-a-camera)

In a hierarchical state machine, related states can share event handlers and resources through a common parent. The [HSM foundations guide](doc/hsm-foundations.md) introduces this approach to system design and links to David Harel's original paper on statecharts.

## Contents

- [Key features](#key-features)
- [Quick example](#quick-example)
- [Build and test](#build-and-test)
  - [Visual Studio Code](#visual-studio-code)
  - [Code coverage](#code-coverage)
- [Integrating the library](#integrating-the-library)
- [Reference examples](#reference-examples)
- [Documentation](#documentation)
- [Paper and license](#paper-and-license)

## Key features

- One state class for leaves, exclusive groups and parallel regions
- External and local transitions with child-first event selection
- Entry, exit, and transition actions
- Shallow and deep history
- Orthogonal regions that respond to the same event
- Ordered child links and a root workspace allocated during setup
- No heap allocation by the core during `start()`, `dispatch()` or `stop()` after successful preparation

See [Library architecture](doc/library-architecture.md) for the dispatch rules, memory requirements, and object lifetimes.

## Quick example

A camera can pause recording without closing the output file. The parent state `ClipSession` manages the file and encoder, while its children control whether the camera writes frames. A single `FinishClip` handler on the parent works in both `Recording` and `Paused`.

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

Here `camera` is the root state. After linking the children and setting the initial child of each exclusive group, prepare the tree once. Dispatch events through the root.

```cpp
if (!camera.prepare() || !camera.start())
    return 1;

camera.dispatch(Event::StartClip);  // Recording
camera.dispatch(Event::Pause);      // Paused, with ClipSession still active
camera.dispatch(Event::FinishClip); // Previewing
camera.stop();
```

[Getting started](doc/getting-started.md#build-the-same-camera-as-a-tree) includes a complete C++17 program with checks after each event.

## Build and test

The build requires CMake 3.20 or later and a C++17 toolchain. On Linux with a single-configuration generator, run these commands from the repository root.

```sh
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug
ctest --test-dir build/debug --output-on-failure --no-tests=error
```

On Windows with Visual Studio 2019 and the v142 C++ tools, use the provided presets.

```powershell
cmake --preset vs2019
cmake --build --preset vs2019-debug
ctest --preset vs2019-debug
```

To build and test the Release configuration, use `vs2019-release` in the last two commands.

A full run includes **39 tests**. Use `-L hsm-unit` for the 31 [library tests](tests/README.md), `-L camera-example` for the seven camera traces, or `-L detector-example` for the Moore and Mealy comparison. The [GitHub Actions workflow](.github/workflows/ci.yml) runs both Debug and Release builds on Windows and Ubuntu for every push and pull request.

**C++ formatting.** Use clang-format 22.1.2 to match CI. To enable the [pre-commit hook](.githooks/pre-commit), run `git config --local core.hooksPath .githooks` once per clone. The hook checks the staged contents of changed C++ files without modifying them. If a check fails, run `clang-format -i <file>`, review the diff, and stage the intended changes again. CI checks all tracked C++ files on pushes and pull requests.

### Visual Studio Code

Open the repository root in VS Code (`code .` from a terminal). Install CMake 3.20 or later and a C++17 toolchain. The tasks use the Visual Studio 2019 preset with the v142 tools on Windows and CMake's default generator on Linux and macOS. The [recommended extensions](.vscode/extensions.json) provide C++ language support, compiler diagnostics, and CMake integration.

The [workspace tasks](.vscode/tasks.json) configure and build the project automatically. Press **Ctrl+Shift+B** (**Cmd+Shift+B** on macOS) for a Debug build, or open the Command Palette and select **Tasks: Run Task** to choose any of the following tasks.

| Tasks | Action |
|---|---|
| `HSM: Configure (Debug)` / `HSM: Configure (Release)` | Generate the CMake build files. |
| `HSM: Build (Debug)` / `HSM: Build (Release)` | Configure and build all examples and tests. |
| `HSM: Run example (Debug)` / `HSM: Run example (Release)` | Build the project, choose one of the eight examples, and run it with verbose CTest output. |
| `HSM: Test (Debug)` / `HSM: Test (Release)` | Build the project and run the full CTest suite. |

The tasks keep their build files in `build/vscode/debug` and `build/vscode/release`. Both directories are ignored by Git. The integrated terminal shows build messages, camera action traces, and test results.

### Code coverage

The Ubuntu coverage job runs all examples and tests with GCC coverage instrumentation. It publishes coverage of the library headers in `include/hsm/` to [Codecov](https://app.codecov.io/gh/ironphill/hsm).

The upload uses GitHub Actions OIDC authentication for pushes and pull requests within the upstream repository. Public fork pull requests use tokenless uploads. Standalone forks and Dependabot runs generate the coverage report without uploading it.

To generate the same report locally on Linux, install GCC, its matching `gcov`, and `gcovr`. Run these commands from the repository root using a fresh coverage build directory.

```sh
cmake -S . -B build/coverage -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=g++ -DHSM_ENABLE_COVERAGE=ON
cmake --build build/coverage --parallel
ctest --test-dir build/coverage --parallel 1 --output-on-failure --no-tests=error
gcovr --root . --filter '^include/hsm/' --cobertura-pretty \
    --cobertura build/coverage/coverage.xml --print-summary build/coverage
```

Coverage instrumentation is opt-in and supports GCC and Clang with the GNU-style driver. The ordinary library and build require no coverage tools.

## Integrating the library

With CMake 3.20 or later, add the repository root as a subdirectory and link your application to `hsm::hsm`. This interface target supplies the include path and requires C++17 or later. The following example assumes the repository is in `third_party/hsm`.

```cmake
add_subdirectory(third_party/hsm hsm-build)
add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE hsm::hsm)
```

When added as a subdirectory, HSM defines only the library and its alias. To build the examples, run the tests or enable coverage, [configure HSM as the top-level project](#build-and-test).

For a build without CMake, compile in C++17 mode and add `third_party/hsm/include` to the compiler's include path. With either build method, include headers relative to that directory, for example `#include <hsm/tree/state.hpp>`.

## Reference examples

Each example directory contains its own CMake project, source files and supporting headers. To build one example from the repository root, run

```sh
cmake -S examples/camera_flat -B build/flat -DCMAKE_BUILD_TYPE=Release
cmake --build build/flat --config Release
```

The example finds the public HSM headers in `include/` automatically. If you copy the example elsewhere, pass `-DHSM_INCLUDE_DIR=/path/to/hsm/include` when configuring it. The directory must contain `hsm/tree/state.hpp`. No other example or test files are required.

| Program | Demonstrates |
|---|---|
| [`moore_mealy`](examples/moore_mealy/README.md) | Two flat machines detect overlapping `101` sequences and trace the output of each bit. |
| [`camera_flat`](examples/camera_flat/camera_flat.cpp) | Previewing and recording in a two-state machine, including frame handling and clip entry and exit. |
| [`camera_hierarchical`](examples/camera_hierarchical/camera_hierarchical.cpp) | Recording and pausing inside a clip session with a parent-owned finish transition. |
| [`camera_hierarchical_history`](examples/camera_hierarchical_history/camera_hierarchical_history.cpp) | Ordinary, shallow, and deep reentry after the camera powers off while paused. |
| [`camera_clip`](examples/camera_clip/camera_clip.cpp) | A table-driven recorder with preparation, frame handling, pause, and fault recovery. |
| [`camera_product`](examples/camera_product/camera_product.cpp) | Coordinated capture and storage transitions and an application-owned queue for internal events. |
| [`camera_hierarchical_product`](examples/camera_hierarchical_product/camera_hierarchical_product.cpp) | Power and standby modes around a parallel group containing capture and storage. |
| [`camera_history`](examples/camera_history/camera_history.cpp) | Exclusive history, parallel restart and clearing a subtree. |

All examples run without camera hardware. The camera programs simulate device operations and verify state configurations or action traces.

## Documentation

| Guide | What it covers |
|---|---|
| [HSM foundations](doc/hsm-foundations.md) | Statecharts, hierarchy, history, and orthogonal regions illustrated with diagrams. |
| [Getting started](doc/getting-started.md) | A complete camera recorder program with build instructions and expected results. |
| [Library architecture](doc/library-architecture.md) | The C++ interfaces, transition paths, callback order, and memory use. |
| [State tree design](doc/simplified-tree-design.md) | Ownership, broadcast order, transition conflicts and benchmark results. |
| [Test documentation](tests/README.md) | What each test verifies and how to run it individually. |
| [Research paper](paper/hsm-cpp17.tex) | Statechart semantics, implementation choices, and costs for embedded systems. |

## Paper and license

To build `hsm-cpp17.pdf` from the [LaTeX source](paper/hsm-cpp17.tex), run `latexmk -pdf hsm-cpp17.tex` from `paper/`. The build requires TikZ, `lmodern`, `float`, `geometry`, `hyperref`, and `url`.

The project is available under the [MIT License](LICENSE).
