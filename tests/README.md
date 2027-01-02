<!-- Copyright (c) 2026 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# HSM library tests

The seven suites (31 cases) exercise the public C++17 library directly. They use the standard library and CTest. Each case runs in its own process under CTest, and checks stay enabled in Release builds. On failure, the runner prints the file, line, and failed expression.

## Build and run

From the repository root, configure and build with your CMake toolchain, then select the library tests by label.

```sh
cmake -S . -B build/tests
cmake --build build/tests --config Debug
ctest --test-dir build/tests -C Debug -L hsm-unit --output-on-failure --no-tests=error
```

From the repository root, the Visual Studio 2019 presets also build and run the tests.

```sh
cmake --preset vs2019
cmake --build --preset vs2019-debug
ctest --preset vs2019-debug -L hsm-unit --no-tests=error
```

Use the corresponding `Release` configuration or `vs2019-release` presets to test an optimized build. Run CTest without the label filter to include the seven camera programs and the [Moore and Mealy detector](../examples/moore_mealy/README.md). Select the detector with `-L detector-example`. For all 2,047 binary strings of length zero through ten, it compares each output with a direct check for the suffix `101`. The `camera-example` label selects the seven cameras. The [trace runner](check_trace.cmake) checks the exit code and compares each program's output with its [expected trace](traces/). When changing a scenario, review any changed actions and their order before updating the expected file.

Each unit test name follows `hsm.<suite>.<case>`. To run one case from the repository root, use its full name.

```sh
ctest --test-dir build/tests -C Debug -R '^hsm\.tree_hierarchy\.local_and_external$' --output-on-failure --no-tests=error
```

## State tree

The 31 tree cases use [`State<Event>`](../include/hsm/tree/state.hpp). The [shared probe](tree_probe.hpp) records callback order and the configuration seen by actions. Filter with `-R "^hsm[.]tree_"` for all seven suites.

| Suite | Cases | What the checks cover |
|---|---:|---|
| [`tree_structure`](tree_structure_tests.cpp) | 6 | Inactive branch validation, invalid options, a leaf root, registration and validation errors, retry and freeze, parallel arity, a chain of 2,048 nodes and 2,048 sibling leaves. |
| [`tree_flat`](tree_flat_tests.cpp) | 3 | Consumption, self-transition order, foreign targets, invalid requests and reentry from callbacks. |
| [`tree_hierarchy`](tree_hierarchy_tests.cpp) | 5 | Parent fallback and exit order, local and external boundaries, ancestor targets and explicit targets inside parallel branches. |
| [`tree_parallel`](tree_parallel_tests.cpp) | 8 | Shutdown snapshots, restart, registration order, shared fallback, competing exits, invalid peers, nested regions, paused capture with ready storage and guards that read the old configuration. |
| [`tree_history`](tree_history_tests.cpp) | 5 | Replacing saved selections, initial, shallow and deep entry, clearing, restoring parallel regions, immediate reentry and retry after conflict. |
| [`tree_broadcast`](tree_broadcast_tests.cpp) | 2 | Queued effects and delivery order, overflow, cycle limit and queue reset. |
| [`tree_qualification`](tree_qualification_tests.cpp) | 2 | All 729 length-six sequences of three flat camera events and a count of heap requests after preparation, including rejection and restart. |

For optional timings after a Visual Studio Release build, run `build/tests/tests/Release/hsm_test_tree_qualification.exe benchmark`. With a single-configuration generator omit `Release/` from that path and configure with `-DCMAKE_BUILD_TYPE=Release`. See the [workloads and results](../doc/simplified-tree-design.md#performance-comparison). Timing is independent of the pass criteria.
