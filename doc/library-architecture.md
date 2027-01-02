<!-- Copyright (c) 2026 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# Library architecture

## State tree

The [tree API](../include/hsm/tree/state.hpp) represents the entire active configuration with one root and ordinary state objects. The same class can represent a leaf, an exclusive composite or a parallel composite. [Build the five-state camera](getting-started.md#build-the-same-camera-as-a-tree) or read the [design and measurements](simplified-tree-design.md).

| Operation | Contract |
|---|---|
| `add_child(child)` | Store a borrowed pointer. Reject cycles, multiple parents, duplicate links and prepared nodes. |
| `set_initial(child)` | Choose a direct child of an exclusive node. Required for each exclusive composite. |
| `prepare()` | Validate from the root, allocate the execution workspace and freeze links. Inspect `error` and `node` on failure. Allocation failure can throw. |
| `start(mode)` | Activate defaults or saved history. A parallel node enters every region. Only a prepared, stopped root can start. |
| `dispatch(event)` | Select from one configuration and commit one synchronous step. Nested dispatch returns `InactiveOrBusy`. |
| `stop()` | Save history and exit in reverse preorder. No lifecycle calls run from destructors. |
| `clear_history(scope)` | Clear a prepared node or its entire subtree between operations. Active states remain unchanged. |

The application owns all state objects. Register them at stable addresses, stop the root before destroying any of them and keep every transition target alive. States cannot be copied or moved. Each non-root node has exactly one parent. `parent()` returns that immediate parent or null for the root. `is_active()` tests membership in the published configuration, including active ancestors. `active_child()` is non-null only for an active exclusive composite. `for_each_active_leaf(visitor)` visits active leaves of the receiver's subtree in registration order and passes each as a const reference. Serialize access and keep visitors read-only.

### Selecting and committing a tree event

1. Walk active nodes in postorder. A handled event suppresses ancestor fallback on its path. All sibling regions still participate. A shared parent sees the event once if all children decline it.
2. Check every request before invoking actions. External transitions retain the deepest common proper ancestor. Local transitions retain an exclusive source and require a proper descendant. A direct jump between different regions of a shared parallel node returns `InvalidTransition`. An outside transition into one region enters its peers at their defaults.
3. Plan exits and entries in scratch fields. If one plan exits another selected handler or overlaps another exit set, return `Conflict`. No action runs and the published configuration and history stay intact. Handle shared shutdown events at the common parent and have its children decline those events.
4. Exit in reverse preorder. Call `on_transition(event, target)` for transitions and `on_handled(event)` for targetless consumption in registration order. These callbacks see the old configuration. Commit all active flags, children and history before running any entry in preorder.
5. Return `Transitioned` for any executed transition, `Handled` for consumption alone or `Unhandled` if all declined. Let the application [drain queued broadcasts](../examples/camera_product/broadcast.hpp) after the call returns. Reset the queue before reuse after a failed or abandoned session.

The target is a live object in the same prepared tree. Keep callbacks nonthrowing. A const selector can still mutate an external reference, so avoid I/O, event posting and writes during selection. Transfer those operations to effects. A failed selection cannot undo application side effects.

Shallow entry restores an exclusive node's previous direct child and enters defaults below it. A shallow parallel restart uses all region defaults. Deep entry restores all remembered branches. Each exited composite stages its outgoing selection before history resolution. An external self-transition can therefore restore its just-exited configuration. Missing history falls back to defaults for the affected subtree.

### Tree storage

Child vectors grow during registration. Preparation uses an explicit stack and assigns preorder intervals and postorder indices. One root-owned vector holds a slot for each node, including its current and staged selection, history and action markers. Dispatch scans the table even if only one leaf is active. A transition may also walk parent chains. The core allocates no heap storage during start, dispatch or stop. Allow for temporary allocation during preparation and retained vector capacity. A system that prohibits all setup allocation would need a different storage policy.

For N nodes, D maximum depth and R selected transitions, valid disjoint plans take O(N + R D) work outside callbacks. Each transition can walk up the parent chain, while the outgoing and incoming subtrees of independent transitions are disjoint. See the [benchmark methodology](simplified-tree-design.md#performance-comparison).

### Application files

| Responsibility | Example |
|---|---|
| Register states by reference and set defaults | [Recording session](../examples/camera_hierarchical/session.hpp) |
| Select a transition using a peer as a guard | [Preview](../examples/camera_product/preview.hpp) |
| Manage a resource across child transitions | [Clip session](../examples/camera_hierarchical/clip.hpp) |
| Restore the previous branch | [Power-on handler](../examples/camera_hierarchical_history/off.hpp) |
| Bind table-driven rules to live objects | [Clip state](../examples/camera_clip/clip_state.hpp) |
| Queue internal events and bound the drain | [Broadcast driver](../examples/camera_product/broadcast.hpp) |
