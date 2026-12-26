<!-- Copyright (c) 2026 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# HSM library tests

The six suites exercise the public C++17 library directly. They use the standard library and CTest. Each case runs in its own process under CTest, and checks stay enabled in Release builds. On failure, the runner prints the file, line, and failed expression.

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

Use the corresponding `Release` configuration or `vs2019-release` presets to test an optimized build. Run CTest without the label filter to include the seven camera examples.

Each CTest name follows `hsm.<suite>.<case>`. To run one case from the repository root, use its full name.

```sh
ctest --test-dir build/tests -C Debug -R '^hsm\.hierarchical_machine\.local_transition_retains_declaring_composite$' --output-on-failure --no-tests=error
```

## Event results

CTest prefix `hsm.event_result.`

| Case | Setup and expected behavior |
|---|---|
| `unhandled_default` | Default-constructs a `Reaction` and calls `unhandled()`. Both produce `Unhandled` with an empty target, external transition kind, and ordinary entry mode. |
| `handled_has_no_target` | Calls `handled()` and checks `Handled`, an empty target, and the default kind and entry mode. The result describes consumption without a state change. |
| `transition_metadata` | Compares `go(First)` with `go(Second, Local, Deep)`. Both produce `Transition` with the requested target. The ordinary form supplies `External` and `Initial`, and the explicit form preserves `Local` and `Deep`. |

## Shared hierarchy fixture

The topology, history, and hierarchical-machine tests use this tree unless a case specifies a different topology. `Root` enters `Online`, which enters `Idle`. A transition to `Session` enters `Recording` by default. `Offline` defaults to `Standby`, while `Service` gives that branch a distinct nondefault leaf for ancestry and history tests.

| State | Parent | Initial child |
|---|---|---|
| `Root` | — | `Online` |
| `Online` | `Root` | `Idle` |
| `Idle` | `Online` | — |
| `Session` | `Online` | `Recording` |
| `Recording` | `Session` | — |
| `Paused` | `Session` | — |
| `Offline` | `Root` | `Standby` |
| `Standby` | `Offline` | — |
| `Service` | `Offline` | — |

## Topology

CTest prefix `hsm.topology.`

| Case | Setup and expected behavior |
|---|---|
| `root_and_default_leaves` | Validates the shared model and checks its root, selected immediate parent and default links, and the absence of links at the root or a leaf as appropriate. Resolving `Root`, `Session`, and `Offline` yields `Idle`, `Recording`, and `Standby`. Resolving `Service` returns `Service`. |
| `ancestry_and_invalid_ids` | Tests ancestry for the same state, a descendant, a reversed relationship, and separate branches. Passes a negative ID and the `Count` sentinel to the index and traversal queries and expects them to reject both values. |
| `external_boundaries` | Checks the deepest common proper ancestor for siblings, leaves in branches of unequal depth in both directions, a composite and its descendant in both directions, and external self-transitions. A transition with the root as a source or target retains no ancestor. |
| `single_state_tree` | Builds a model containing only `Root`. That state is both root and initial leaf, lies within itself, and has no parent, child, or retained ancestor for an external self-transition. |
| `reject_multiple_roots` | Builds a table with two parentless states. The topology is invalid and its root and traversal queries return empty or false. |
| `reject_missing_root` | Builds two states that each name the other as parent and default child. Since every node has a parent, the topology has no root and is rejected. |
| `reject_bad_parent` | Gives `Paused` a negative parent ID and then the out-of-range `Count` value. Each malformed table is rejected before traversal can use the invalid index. |
| `reject_bad_default_child` | Sets `Online`'s default to its grandchild `Paused`, a leaf in the other branch, and an out-of-range ID. A default must be an immediate child in the same table, so all three models are invalid. |
| `reject_composite_without_default` | Removes `Session`'s initial child while preserving its children. The table is rejected because ordinary entry cannot resolve a default path through that composite. |
| `reject_disconnected_cycle` | Supplies one valid root and two other states in a parent cycle. Validation rejects the table because those states cannot reach the root, even though the table has exactly one parentless node. |

## Flat machine

CTest prefix `hsm.flat_machine.`

| Case | Setup and expected behavior |
|---|---|
| `registry_uses_live_references` | Compile-time checks cover construction from a state lvalue and rejection of temporary states, `nullptr`, and an empty registry. At runtime the caller rebinds its copy of a registry slot after constructing the machine. The machine uses its original binding and observes a subsequent change to that state's reaction. |
| `start_stop_and_restart` | Checks inactive dispatch and stop, starts `Second`, and rejects a second start while it is active. Stops and restarts in `First`, verifying that each successful start or stop invokes exactly the matching entry or exit hook. |
| `invalid_initial_ids` | Attempts to start with negative and out-of-range IDs. Both fail with an empty current state and no lifecycle calls. A subsequent valid start and stop succeed. |
| `handled_and_unhandled_events` | Sends two events to `First`, which ignores one and consumes the other. Checks both dispatch results and confirms that `First` remains active, `Second` is never offered either event, and no lifecycle or transition action runs. |
| `external_transition_order` | Makes `First` return a transition to `Second`. The trace must show the handler, `First` exit, `First` transition action with the original event and target, and `Second` entry. The published current state becomes `Second`. |
| `external_self_transition` | Makes `First` transition to itself. The current ID remains `First`, while the trace still contains its exit, transition action, and reentry in order. |
| `invalid_transitions_are_rejected` | Submits requests with no target, a negative or out-of-range target, a local kind, and shallow or deep history entry. Each returns `InvalidTransition`, preserves `First`, and records only the original handler call. |
| `reentrant_operations_are_rejected` | From entry, handler, exit, and transition callbacks, attempts nested `start()`, `stop()`, and `dispatch()`. The operations are rejected during each callback. The current ID visible to callbacks belongs to the last completed step, and shutdown leaves the machine inactive. |

## Hierarchical machine

CTest prefix `hsm.hierarchical_machine.`

| Case | Setup and expected behavior |
|---|---|
| `start_stop_and_restart` | Starts the shared tree and checks entry from `Root` down to `Idle`. Stop exits in reverse order. Inactive operations and a duplicate start are rejected, and a subsequent start follows the same default path. |
| `rejects_invalid_model` | Removes the root default from a model with children and supplies a full registry. Start fails without entering anything, and dispatch reports `InactiveOrBusy`. |
| `rejects_incomplete_registry` | Leaves the `Service` slot null on a branch that is inactive at startup. Start still fails before any entry callback, verifying the requirement for a complete registry. |
| `leaf_can_handle_without_bubbling` | Configures `Idle` to consume the event and `Online` to request a transition if called. Only `Idle` receives it, the result is `Handled`, and the active leaf remains `Idle`. |
| `unhandled_event_bubbles_to_root` | Enters `Recording` and has each state return `Reaction::unhandled()`. Observes `Recording`, `Session`, `Online`, and `Root` in that order. The leaf remains `Recording` and dispatch returns `Unhandled`. |
| `parent_transition_exits_active_branch` | From `Recording`, lets the event bubble to `Online`, which targets `Offline`. Exits start at `Recording` and continue through `Session` and `Online`. The action belongs to `Online` and receives `Offline` as the target. Entry follows `Offline` to `Standby` and retains `Root`. |
| `composite_target_enters_default_child` | Transitions from `Idle` to `Session`. The transition action receives `Session` as the declared target. Entry runs for `Session` and then `Recording`, which becomes the active leaf. `Online` stays active. |
| `sibling_transition_retains_common_parent` | Transitions from `Recording` to `Paused` under `Session`. Only `Recording` exits and `Paused` enters, with the action owned by `Recording`. `Session` and its ancestors stay active. |
| `external_self_transition` | Requests an external `Idle` to `Idle` transition. `Idle` exits and reenters around its transition action, while the parent remains active. |
| `external_composite_to_descendant` | Handles an event on `Session` while `Recording` is active and targets `Paused` externally. Both `Recording` and `Session` exit. After the action on `Session`, entry runs for `Session` and `Paused`. |
| `local_transition_retains_declaring_composite` | Uses the same `Session`-to-`Paused` transition with local kind. `Recording` exits, the action runs on `Session`, and `Paused` enters. There are no exit or entry calls on `Session` itself. |
| `local_transition_enters_nested_defaults` | From `Idle`, `Online` declares a local transition to `Session`. `Online` stays active while `Idle` exits. The action targets `Session`, and entry follows `Session` to its default leaf `Recording`. |
| `invalid_local_transitions_are_rejected` | Has `Online` request local transitions to itself, sibling `Offline`, and ancestor `Root`. Each is invalid because the target must be a proper descendant. The active path and lifecycle trace are unchanged apart from the handler search. |
| `invalid_transition_preserves_active_path` | `Idle` returns requests with no target, invalid IDs, or deep entry on a machine without history. Each fails after the `Idle` handler, before ancestor handling or transition callbacks, and leaves `Idle` active. |
| `root_transition_reenters_root` | Lets an event reach `Root`, which requests an external transition to `Offline`. The old path exits through `Root`. The action then runs on `Root`, followed by entry through `Root`, `Offline`, and `Standby`. |
| `history_entry_restores_requested_depth` | In three fresh machines, exits `Online` while `Paused` is active and returns from `Standby` to `Online`. Ordinary entry ends in `Idle`, shallow entry chooses `Session` and defaults to `Recording`, and deep entry restores `Paused`. Every transition effect sees `Online` as the declared target. |
| `history_entry_rejects_leaf_target` | Uses a history-enabled machine and requests shallow and deep entry into leaf `Paused`. Each returns `InvalidTransition` with no exits or entries and preserves `Idle` as the active leaf. |
| `shutdown_records_history` | Stops while `Paused` is active and checks exits through `Session`, `Online`, and `Root`. The history helper can subsequently resolve `Root` deeply to `Paused`. Ordinary restart still enters `Idle`. |
| `reentrant_operations_are_rejected` | Attempts nested start, stop, and dispatch from every callback on the startup path, an `Idle`-to-`Session` transition, and shutdown. The nested calls are rejected, and each callback sees the leaf from the last completed step. |

## Exclusive history

CTest prefix `hsm.history.`

| Case | Setup and expected behavior |
|---|---|
| `defaults_and_fallback` | Queries an empty history for `Online`. Ordinary entry uses `Idle`, including when a fallback is supplied. Shallow and deep queries use `Idle` with no fallback, `Paused` for a leaf fallback, and `Recording` for a fallback to composite `Session`. |
| `shallow_and_deep_entry` | Records an exit from `Paused` up to `Root`. `Online`'s shallow history selects `Session` and follows its default to `Recording`. Deep history reaches `Paused` and takes precedence over a valid fallback. Ordinary entry still selects `Idle`. |
| `retained_composite_preserves_history` | Saves `Paused` under `Session` while retaining `Online`. Later records exits with `Session` and then `Recording` as the retained boundary. Those calls leave the saved child of `Session` intact and leave `Online` without a saved child. |
| `latest_exit_replaces_old_branch` | Records an exit from `Paused`, then a later exit from `Idle`. Both kinds of history for `Online` now resolve to `Idle`, while the nested `Session` slot still remembers `Paused`. A later exit through `Recording` replaces that nested slot. |
| `clear_one_slot` | Clears `Online` after saving the path to `Paused`. Deep entry to `Online` uses its default `Idle`, while deep entry directly to `Session` still resolves to `Paused`. |
| `clear_subtree` | Saves histories for both `Online` and `Offline`, then clears the `Online` subtree. Both `Online` and `Session` return to their defaults. `Offline` still remembers `Service`. |
| `invalid_requests_preserve_history` | Starts with a saved path to `Paused`. Attempts to record a composite or invalid leaf, retain an unrelated or invalid boundary, resolve an invalid owner or fallback, and clear an invalid ID. Each call rejects its input, and the original `Online` and `Session` memories remain usable. |
| `root_exit_records_history` | Records a full exit from `Paused` with no retained boundary. The root's shallow and deep resolutions become `Idle` and `Paused`. Recording a later exit from `Service` with `Root` retained updates `Offline`'s slot and leaves the root's slot intact. |
| `invalid_topology_rejects_operations` | Builds the history helper from a model with an extra root. Validity, record, resolution, and subtree clear all fail safely. |

## Orthogonal product

CTest prefix `hsm.orthogonal_product.`

The two-region fixture starts with capture `Idle` and storage `Empty`. Its callbacks record which region ran, the configuration it saw, and whether it received transition data. It can request `Recording` and `Ready` independently.

| Case | Setup and expected behavior |
|---|---|
| `start_stop_and_publication` | Checks inactive dispatch, start, duplicate start, and stop. Startup publishes the full default tuple and enters capture then storage. Shutdown exits storage then capture, with the old tuple still visible inside both exits, and saves that tuple before becoming inactive. Startup and shutdown callbacks receive no transition metadata. |
| `all_regions_read_one_snapshot` | Both regions select a transition. Each selector, exit, and effect sees the pre-event tuple. Selection runs in declaration order, exits in reverse order, and effects in declaration order. Both entries see the fully updated tuple and run in declaration order. |
| `one_region_changes` | Only capture selects a transition. Both selectors run, and capture alone exits, applies its effect, and reenters. Storage remains `Empty`. |
| `consumed_without_transition` | Storage consumes an event and returns no transition. Dispatch is `Handled`, only storage's effect runs after selection, and neither region exits or enters. The tuple stays at its defaults. |
| `unhandled_event_leaves_configuration_unchanged` | Neither selector consumes or requests a transition. Both are consulted, no actions run, the configuration stays at its defaults, and dispatch is `Unhandled`. |
| `transition_metadata_and_implicit_handled` | Supplies a capture transition with `consumed == false`, a declaring source, a composite declared target, a different destination leaf, and local kind. Dispatch reports `Handled`, publishes the destination leaf, and forwards those fields unchanged to exit, effect, and entry. |
| `optional_callbacks` | Constructs a two-region product with just the initial leaves. Start, dispatch, and stop succeed with absent callbacks. Dispatch returns `Unhandled`, the default configuration stays intact, and the trace is empty. |
| `history_falls_back_to_defaults` | Calls `start_from_history()` before any saved configuration exists. Both regions enter their initial states in order, and the saved slot stays empty while the product is active. |
| `history_restores_full_tuple` | Changes both regions, stops, and checks that the saved tuple is `(Recording, Ready)`. History start restores and publishes that tuple before running both entries. Ordinary start uses defaults, and a later stop replaces the saved tuple with those defaults. |
| `clear_history_preserves_active_configuration` | Clears saved history while `(Recording, Ready)` is active, checks that the active tuple is intact, and stops to save it again. Clearing while stopped makes the next history start use defaults. |
| `reentrant_operations_are_rejected` | During selection and lifecycle callbacks, attempts nested start, history start, stop, clear, and dispatch. All nested calls are rejected. The outer transition still commits both region updates and saves them on stop. |
| `three_regions_allow_repeated_state_types` | Uses three regions with the same enum type and different initial values. Selectors receive their own leaves in declaration order, the new tuple has the expected value at each position, and exits run in reverse order during both transition and shutdown. |
