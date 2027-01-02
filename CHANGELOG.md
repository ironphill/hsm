<!-- Copyright (c) 2026 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# Changelog

## 2.0.0 - Unreleased

This is a breaking change. The library now uses [`hsm::tree::State<Event>`](include/hsm/tree/state.hpp) for all statecharts. The separate machine, topology, registry, product and history implementations have been removed. The published 1.0.0 tag remains the historical reference.

### Migrating a camera

1. Include `<hsm/tree/state.hpp>`. Keep the CMake target `hsm::hsm`. Use a named state object for each node and keep the objects at stable addresses until shutdown.
2. Register children with `add_child`. Use `set_initial` for each exclusive composite. Construct a parallel node with `hsm::tree::Composition::Parallel` and add one child per region.
3. Call `prepare()` once on the root. Child vectors and preparation require a heap during setup. After successful preparation the links stay fixed. Use `start()` for the configured defaults or supply a history mode. Arbitrary startup IDs are no longer supported.
4. Override `Reaction handle(const Event&) const noexcept`. Return `Reaction::go(target)` with a state reference. Move actions out of selection into `on_handled` or `on_transition`. A transition reports `DispatchResult::Transitioned`. Entry callbacks see all newly active states.
5. Dispatch from the root. Use `is_active()` for a guard or `for_each_active_leaf` to inspect the whole configuration. Check for `Conflict` and `InvalidTransition` before sending any follow-up. Stop the root before destroying any state.

The seven camera targets retain their names. Each [example directory](README.md#reference-examples) builds independently with the public HSM headers. CTest verifies their output against [saved traces](tests/traces/). See the [walkthrough](doc/getting-started.md) and [design](doc/simplified-tree-design.md).

## 1.0.0 - 2026-12-26

HSM 1.0.0 is a header-only C++17 library. It uses fixed-capacity storage and requires only the C++ standard library.

### Library

- Flat and hierarchical machines support entry, exit, and transition actions. In a hierarchy, unhandled events pass from the active leaf to its ancestors.
- Hierarchical machines support external and local transitions. Shallow history restores the last active child of a composite, while deep history restores the path to the last active leaf.
- Orthogonal regions select transitions from the same pre-event configuration. The product can save and restore the active states of all regions together.
- Public headers use leading underscores for class member fields, and `FlatMachine` documents its `Id`, `Event`, and `N` template parameters.

### Updating an existing build

The CMake project now lives at the repository root and declares version `1.0.0`. If you used the previous directory layout, update the paths below. Paths are relative to the HSM repository root.

| Build setting | Previous layout | 1.0.0 |
|---|---|---|
| CMake source directory | `code/` | `.` |
| Directory passed to `add_subdirectory()` | `code/lib/` | Repository root |
| Compiler include directory | `code/lib/` | `include/` |
| Examples and tests | `code/examples/`, `code/tests/` | [examples/](examples/), [tests/](tests/) |

Use a fresh build directory so CMake picks up the new source path. Keep linking to `hsm::hsm` and using existing include directives such as `#include <hsm/hierarchical_machine.hpp>`. Adding HSM as a [CMake subdirectory](README.md#integrating-the-library) brings in only the library target and its alias.

### Examples and documentation

- The camera examples use `Reaction` as their local alias for `hsm::objects::EventResult<Id>`. Applications can keep their existing aliases without changes to `handle()`.
- [Seven camera examples](README.md#reference-examples) demonstrate the library without camera hardware. The flat camera example now groups its state objects and machine in a dedicated `CameraMachine` fixture. CTest runs the examples alongside 61 library tests.
- The [getting started guide](doc/getting-started.md) walks through a five-state camera recorder. The [architecture guide](doc/library-architecture.md) explains dispatch, callback order, and memory use.
- The paper source is now [hsm-cpp17.tex](paper/hsm-cpp17.tex). See the [PDF build instructions](README.md#paper-and-license).
