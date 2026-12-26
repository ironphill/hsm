<!-- Copyright (c) 2026 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# Implementing Hierarchical State Machines in C++17

[![C++ tests](https://github.com/ironphill/hsm/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/ironphill/hsm/actions/workflows/ci.yml)
[![Code coverage](https://codecov.io/gh/ironphill/hsm/branch/master/graph/badge.svg)](https://app.codecov.io/gh/ironphill/hsm)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

HSM is a header-only C++17 library for flat and hierarchical state machines. It depends only on the C++17 standard library.

**Version 1.0.0** · [Changelog and migration guide](CHANGELOG.md) · [Getting started](doc/getting-started.md)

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

- Flat machines and hierarchical machines with nested states
- External and local transitions in hierarchical machines
- Entry, exit, and transition actions
- Shallow and deep history
- Orthogonal regions that respond to the same event
- Fixed-capacity storage for embedded systems
- No heap allocation by the core during startup, dispatch, or shutdown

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

Once the states and hierarchy are registered, the application drives the machine by dispatching events.

```cpp
machine.start();                     // Previewing
machine.dispatch(Event::StartClip);  // Recording
machine.dispatch(Event::Pause);      // Paused
machine.dispatch(Event::FinishClip); // Previewing
machine.stop();
```

[Getting started](doc/getting-started.md) walks through the hierarchy, the event handlers, and a complete C++17 program that checks each transition.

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

For version 1.0.0, a full CTest run should report **68 tests passed**. This includes seven camera examples and 61 [library tests](tests/README.md) across six suites. Add `-L hsm-unit` to either CTest command to run only the library tests. The [GitHub Actions workflow](.github/workflows/ci.yml) runs both Debug and Release builds on Windows and Ubuntu for every push and pull request.

**C++ formatting.** Use clang-format 22.1.2 to match CI. To enable the [pre-commit hook](.githooks/pre-commit), run `git config --local core.hooksPath .githooks` once per clone. The hook checks the staged contents of changed C++ files without modifying them. If a check fails, run `clang-format -i <file>`, review the diff, and stage the intended changes again. CI checks all tracked C++ files on pushes and pull requests.

### Visual Studio Code

Open the repository root in VS Code (`code .` from a terminal). Install CMake 3.20 or later and a C++17 toolchain. The tasks use the Visual Studio 2019 preset with the v142 tools on Windows and CMake's default generator on Linux and macOS. The [recommended extensions](.vscode/extensions.json) provide C++ language support, compiler diagnostics, and CMake integration.

The [workspace tasks](.vscode/tasks.json) configure and build the project automatically. Press **Ctrl+Shift+B** (**Cmd+Shift+B** on macOS) for a Debug build, or open the Command Palette and select **Tasks: Run Task** to choose any of the following tasks.

| Tasks | Action |
|---|---|
| `HSM: Configure (Debug)` / `HSM: Configure (Release)` | Generate the CMake build files. |
| `HSM: Build (Debug)` / `HSM: Build (Release)` | Configure and build all examples and tests. |
| `HSM: Run example (Debug)` / `HSM: Run example (Release)` | Build the project, choose one of the seven examples, and run it with verbose CTest output. |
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

For a build without CMake, compile in C++17 mode and add `third_party/hsm/include` to the compiler's include path. With either build method, include headers relative to that directory, for example `#include <hsm/hierarchical_machine.hpp>`.

## Reference examples

| Program | Demonstrates |
|---|---|
| [`camera_flat`](examples/camera_flat) | Previewing and recording in a two-state machine, including frame handling and clip entry and exit. |
| [`camera_hierarchical`](examples/camera_hierarchical) | Recording and pausing inside a clip session with a parent-owned finish transition. |
| [`camera_hierarchical_history`](examples/camera_hierarchical_history) | Ordinary, shallow, and deep reentry after the camera powers off while paused. |
| [`camera_clip`](examples/camera_clip) | A table-driven recorder with preparation, frame handling, pause, and fault recovery. |
| [`camera_product`](examples/camera_product) | Coordinated capture and storage transitions and an application-owned queue for internal events. |
| [`camera_hierarchical_product`](examples/camera_hierarchical_product) | An outer power and standby hierarchy that starts and stops an orthogonal capture and storage product. |
| [`camera_history`](examples/camera_history) | History fallback and clearing in an exclusive hierarchy, and restoration of an orthogonal product's full tuple. |

The examples simulate camera operations and verify state configurations or action traces. They run on a desktop without camera hardware.

## Documentation

| Guide | What it covers |
|---|---|
| [HSM foundations](doc/hsm-foundations.md) | Statecharts, hierarchy, history, and orthogonal regions illustrated with diagrams. |
| [Getting started](doc/getting-started.md) | A complete camera recorder example with build instructions and expected results. |
| [Library architecture](doc/library-architecture.md) | The C++ interfaces, transition paths, callback order, and memory use. |
| [Test documentation](tests/README.md) | What each test verifies and how to run it individually. |
| [Research paper](paper/hsm-cpp17.tex) | Statechart semantics, implementation choices, and costs for embedded systems. |

## Paper and license

To build `hsm-cpp17.pdf` from the [LaTeX source](paper/hsm-cpp17.tex), run `latexmk -pdf hsm-cpp17.tex` from `paper/`. The build requires TikZ, `float`, `geometry`, `hyperref`, and `url`.

The project is available under the [MIT License](LICENSE).
