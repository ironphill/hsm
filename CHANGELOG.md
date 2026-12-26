<!-- Copyright (c) 2026 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# Changelog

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
- [Seven camera examples](README.md#reference-examples) demonstrate the library without camera hardware. The flat camera example now groups its state objects and machine in a dedicated `CameraMachine` fixture. CTest runs the examples alongside [61 library tests](tests/README.md).
- The [getting started guide](doc/getting-started.md) walks through a five-state camera recorder. The [architecture guide](doc/library-architecture.md) explains dispatch, callback order, and memory use.
- The paper source is now [hsm-cpp17.tex](paper/hsm-cpp17.tex). See the [PDF build instructions](README.md#paper-and-license).
