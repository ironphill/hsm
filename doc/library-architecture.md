<!-- Copyright (c) 2026 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# Library architecture

The library separates the state hierarchy from the code that handles events. A topology describes how states fit together. The application supplies state objects and their actions. The machine decides which handlers to call and which states to exit and enter.

For the statechart notation, see [HSM foundations](hsm-foundations.md). For a runnable example, see [Getting started](getting-started.md).

## Components

| Component | Purpose |
|---|---|
| [`State<Id, Event>`](../code/lib/hsm/state.hpp) | Defines the required `handle()` method and optional `on_entry()`, `on_exit()`, and `on_transition()` actions. |
| [`EventResult<Id>`](../code/lib/hsm/event_result.hpp) | Reports a handler's decision. A transition request includes the target, transition kind, and entry mode. |
| [`FlatMachine<Id, Event, N>`](../code/lib/hsm/flat_machine.hpp) | Maintains one active state at a time. The application selects the initial state with `start(id)`. |
| [`Topology<Id, N>`](../code/lib/hsm/topology.hpp) | Validates and stores the parent and initial-child links of an exclusive hierarchy. |
| [`HierarchicalMachine<Id, Event, N>`](../code/lib/hsm/hierarchical_machine.hpp) | Stores one active leaf, dispatches events up the hierarchy, and computes exit and entry paths. |
| [`History<Id, N>`](../code/lib/hsm/history.hpp) | Optionally records the last active child of each composite on exit and resolves shallow or deep history on reentry. |
| [`OrthogonalProduct<Event, Context, States...>`](../code/lib/hsm/orthogonal_product.hpp) | Coordinates two or more regions, each with its own active leaf, selector, and optional action callbacks. |

The state interface, handler results, and flat and hierarchical machines belong to `hsm::objects`. The topology, history, and orthogonal product belong to `hsm`.

## State IDs and registration

For a machine with `N` states, the values of the `Id` enum run from zero through `N - 1`. Each ID indexes a registry of state objects. In a hierarchical machine the same ID also indexes the [topology node](../code/lib/hsm/topology_node.hpp) for that state.

- A flat machine stores one `std::reference_wrapper` per state. Its registry must be fully populated at construction.
- A hierarchical machine stores one pointer per state. Its `start()` method rejects a null registry entry or an invalid topology.

The topology checks that there is one root, parent links contain no cycles, and each composite names one of its immediate children as its initial child. On startup, the hierarchical machine enters the root and follows the initial-child links to a leaf.

## Hierarchy and transitions

In an exclusive hierarchy, the active leaf and its ancestors form the active configuration. Event dispatch begins at the leaf. Each handler returns one of three results.

| Handler result | What the machine does |
|---|---|
| `unhandled()` | Tries the parent. If the root also declines the event, dispatch returns `Unhandled`. |
| `handled()` | Stops dispatch without changing the active configuration. |
| `go(target)` | Treats the responding state as the declaring state and validates its transition request. |

The declaring state can be an ancestor of the active leaf. In the [camera recorder](getting-started.md#2-handle-events), `Paused` is the active leaf when `ClipSession` handles `FinishClip`.

### Finding the transition path

An **external transition** retains the deepest common proper ancestor of the declaring state and the declared target. The search starts at their parents. `Topology::external_boundary()` brings the deeper node up to the same depth as the other, then walks both parent chains together until they meet. If they have no common proper ancestor, the machine exits and reenters the root.

A **local transition** keeps the declaring composite active. The target must be a proper descendant of that composite. Flat machines support only external transitions with ordinary entry.

The machine resolves the target to a leaf, following initial-child links for ordinary entry or using [history](#history) when requested. It then performs three steps.

1. **Exit.** The machine calls `on_exit()` from the old leaf upward, stopping before the retained ancestor.
2. **Transition.** It calls `on_transition(event, target)` on the declaring state with the declared target.
3. **Entry.** It calls `on_entry()` from parent to child along the new path, then updates `active_leaf()`.

The camera illustrates how the retained ancestor determines which actions run.

| Event | Declaring state | Retained ancestor | States exited in order | States entered in order |
|---|---|---|---|---|
| `StartClip` | `Previewing` | `On` | `Previewing` | `ClipSession`, `Recording` |
| `Pause` | `Recording` | `ClipSession` | `Recording` | `Paused` |
| `FinishClip` while paused | `ClipSession` | `On` | `Paused`, `ClipSession` | `Previewing` |

The machine computes these paths from parent links on each transition. It stores the entry path temporarily in a fixed-size array and visits it in reverse order. The topology needs no table of paths between every pair of states.

## History

To enable history, construct the hierarchical machine with a `History` object. It supplies the topology and stores the last active immediate child of each composite that exits. A composite that stays active keeps its previous history.

In the [camera history example](../code/examples/camera_hierarchical_history/camera_hierarchical_history.cpp), the camera powers off while paused. The next event targets `On`. The entry mode determines where the camera resumes.

| Entry mode | How the machine descends from `On` | Resulting leaf |
|---|---|---|
| `HistoryEntry::Initial` | Follows the initial child of `On`. | `Previewing` |
| `HistoryEntry::Shallow` | Restores `ClipSession`, then follows its initial child. | `Recording` |
| `HistoryEntry::Deep` | Restores `ClipSession` and its remembered child. | `Paused` |

When no saved child is available, the machine follows the initial-child links. The application can clear one saved child with `clear(id)` or clear a whole subtree with `clear(id, HistoryScope::Subtree)`.

## Orthogonal regions

An orthogonal product stores a tuple with one active leaf per region. In the [capture and storage example](../code/examples/camera_product/camera_product.cpp), both regions can react to the same event. The product processes one event in a fixed order.

1. Every region selector sees the same configuration from the start of dispatch.
2. Regions that selected a transition run their exit actions in reverse declaration order.
3. Regions that consumed the event or selected a transition run their effects in declaration order.
4. The product updates the entire configuration before any entry action runs.
5. Regions that selected a transition run their entry actions in declaration order.

An [outer state](../code/examples/camera_hierarchical_product/camera_hierarchical_product.cpp) can start the product on entry and stop it on exit. Calling `stop()` saves the configuration. The next `start()` uses the initial leaves, while `start_from_history()` restores the saved configuration when available and otherwise uses the defaults.

## Memory and execution

The core allocates no heap memory during startup, dispatch, or shutdown. Registries, history slots, and region configurations have fixed capacity. For embedded systems, include the local `std::array<Id, N>` used during hierarchical entry when estimating stack usage. Account separately for application callbacks, event queues, and driver buffers.

Dispatch is synchronous. A nested call to `dispatch()` on the same machine returns `InactiveOrBusy`. If several tasks share a machine, the application must serialize access. The application also owns any event queue and decides when to deliver events posted by callbacks.

The application owns the state objects and must keep them and any borrowed topology, history, or context alive for the machine's lifetime. Call `stop()` before releasing resources used by exit actions. Destruction alone does not run those actions.

The [library tests](../code/tests/README.md) cover validation, event results, transition order, history, and orthogonal dispatch. The [project README](../README.md) lists all seven reference programs and the build commands.
