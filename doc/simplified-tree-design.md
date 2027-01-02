<!-- Copyright (c) 2026 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# Simplified state tree

The [C++17 implementation](../include/hsm/tree/state.hpp) represents every node with one state class. Start with the [flat camera](../examples/camera_flat/camera_flat.cpp). The [hierarchical camera](../examples/camera_hierarchical/camera_hierarchical.cpp) adds pause and parent handlers. The [parallel camera](../examples/camera_product/camera_product.cpp) adds storage, guards and queued events. All three use the same root operations.

- [Tree model and camera diagram](#2-one-tree-three-shapes)
- [C++ interface](#3-c-interface) and [ownership](#4-storage-ownership-and-validation)
- [Execution contract](#5-execution-contract) and [worked traces](#worked-traces)
- [Implementation milestones](#6-implementation-milestones) and [acceptance tests](#7-verification-and-acceptance)

## 1. Goal and scope

Use one application-facing class, `hsm::tree::State<Event>`, for every node, including the root. The application builds a tree of state objects and calls `start()`, `dispatch()` and `stop()` on its root. A state can supply behavior, contain children, or do both. The root owns execution data for the entire tree.

The tree supports all three [statechart concepts](hsm-foundations.md).

| Concept | Representation | Required behavior |
|---|---|---|
| Hierarchy | Immediate parent pointer and an ordered vector of child pointers | Nest states, share handlers and transition across levels. |
| Orthogonality | A parallel node whose children are region roots | Keep all regions active together. Each region can itself contain exclusive or parallel nodes. |
| Broadcast communication | One dispatch operation at the root | Offer an event to every active region. Allow actions to post events that other regions can receive. |

The camera examples deliver internal events using the project's [queued broadcast model](hsm-foundations.md#dispatch-and-queued-broadcasts). Each event runs to completion before the next one starts. This choice does not claim exact equivalence to every statechart formalism.

The library remains header-only and uses the C++17 standard library. The tree has no worker threads, runtime reparenting, persistent storage or code generator. The application owns all state objects and serializes access.

## 2. One tree, three shapes

| Shape | Children | Rule while active |
|---|---:|---|
| Leaf | 0 | Handles events directly. An exclusive node with no children is a leaf. |
| Exclusive (OR) | 1 or more | Exactly one direct child is active. A flat machine is an exclusive root with only leaf children. |
| Parallel (AND) | 2 or more | Every direct child is active. Each child represents one region. |

Use one `std::vector<State*>` for both compositions. Store the immediate parent in `_parent`. Following parent links reaches the root and also supports event propagation and transition boundaries. Keep region order equal to registration order. Each composite applies its own rule, so an exclusive parent can contain a parallel group and vice versa.

### Camera example

The [paused camera test](../tests/tree_parallel_tests.cpp) combines the [clip hierarchy](../examples/camera_hierarchical/) with the [capture and storage product](../examples/camera_product/). The diagram shows containment. The first child shown for each OR node is its explicitly configured initial child.

```mermaid
flowchart TD
    Root["Camera (OR)"] --> Off
    Root --> Live["Live (AND)"]
    Live --> Capture["Capture (OR)"]
    Live --> Storage["Storage (OR)"]
    Capture --> Previewing
    Capture --> ClipSession["ClipSession (OR)"]
    ClipSession --> Recording
    ClipSession --> Paused
    Storage --> Missing
    Storage --> Ready
```

When the camera is paused with storage available, the active leaves are `Paused` and `Ready`. Their active ancestors are `ClipSession`, `Capture`, `Storage`, `Live` and `Camera`. A single `active_leaf()` cannot describe this configuration.

## 3. C++ interface

Include `<hsm/tree/state.hpp>`. The [state class](../include/hsm/tree/state.hpp) and [reaction types](../include/hsm/tree/reaction.hpp) share the `hsm::tree` namespace. `HistoryEntry` and `HistoryScope` come from [`hsm`](../include/hsm/history_types.hpp).

| State operation | Meaning |
|---|---|
| `add_child(child)`, `set_initial(child)` | Register live objects by reference and designate the initial direct child of each exclusive group. Check both return values. |
| `prepare()` | Validate and freeze the root. The result converts explicitly to `bool` and identifies failures through `error` and `node`. |
| `parent()` | Get the immediate parent, or null at the root. A mutable state returns `State*` and a const state returns `const State*`. |
| `is_active()` | Test whether the published configuration contains this state. An active state may be waiting for an event. Every ancestor of an active leaf is active too. |
| `active_child()` | Get the selected direct child of an active exclusive composite. Returns null for leaves, parallel nodes and inactive states. |
| `for_each_active_leaf(fn)` | Visit each active leaf under this node by const reference in registration order. Use a read-only visitor. |
| `start(mode)`, `dispatch(event)`, `stop()` | Drive the whole tree from its prepared root. Startup defaults to `HistoryEntry::Initial`. |
| `clear_history(scope)` | Clear this node's history or its subtree between operations. The default is `HistoryScope::ThisState`. |

Derive a state only where behavior is needed. A plain state declines every event. A derived state overrides `Reaction handle(const Event&) const noexcept` and returns `Reaction::unhandled()`, `Reaction::handled()` or `Reaction::go(target, kind, entry)`. The default transition is external with ordinary entry. Use `*this` as the target for a self-transition.

Place effects in `on_handled(event)` or `on_transition(event, target)`. The latter receives the declared target by const reference even when it is a composite. Use `on_entry()` and `on_exit()` for resource lifetimes. All hooks are nonthrowing. See the [complete camera](getting-started.md#build-the-same-camera-as-a-tree).

Example construction for a product of two flat regions, with application-specific state instances supplied by the caller. All objects must remain alive through shutdown.

```cpp
using Node = hsm::tree::State<Event>;

bool configure(Node& live, Node& capture, Node& storage,
               Node& previewing, Node& recording,
               Node& missing, Node& ready) {
    // The caller constructs live with Composition::Parallel.
    return live.add_child(capture) && live.add_child(storage) &&
           capture.add_child(previewing) && capture.add_child(recording) &&
           capture.set_initial(previewing) &&
           storage.add_child(missing) && storage.add_child(ready) &&
           storage.set_initial(missing);
}
```

After successful construction, call `live.prepare()`, check its result, then call `live.start()`. The same `live` subtree can instead be attached below a camera root **before preparation**. In that case, only the camera root owns execution.

## 4. Storage, ownership and validation

| Location | Data | Purpose |
|---|---|---|
| Each node | `_parent`, `_children`, `_mode`, `_initial` | Tree structure and default entry. |
| Each prepared node | `_index` and a link to shared execution data | Stable lookup of configuration and history. Keep object identity independent of indices. |
| Root only | Private execution data with node table, postorder indices and subtree ranges | Validate targets, traverse iteratively and compute transition boundaries. |
| Root only | Current and staged active flags, selected children, history slots and temporary plans | Read a stable configuration during selection and publish all changes together. |

**Lifetime.** The application owns the objects. The vector stores non-owning pointers so derived states retain their identity and behavior when the vector grows. Keep objects at stable addresses. A fixture with named members is the simplest option. Construct all states before wiring transitions that refer to siblings. Stop the root before destroying any node. Destructors must never invoke virtual lifecycle callbacks.

**Construction.** Reject self-links, duplicate children, multiple parents, cycles and attachment of prepared nodes. Update the parent pointer only after the vector insertion succeeds. `set_initial()` accepts only an immediate child of an exclusive node. A failed operation leaves earlier successful registrations intact. Do not rely on declaration order to infer an initial child.

**Preparation.** Walk the tree from a parentless root. Validate reciprocal links, unique reachability, exclusive defaults and parallel arity. Reject an initial child on a parallel node. A single leaf root is valid. An unattached object is outside this tree. Reject it if a reaction targets it. Report validation failures with a reason and the offending node. Build the traversal tables and allocate execution storage before freezing the tree. Failed preparation leaves the tree editable and runs no callbacks.

**Memory.** Registration and preparation can throw on allocation failure. Preparation uses an explicit stack and assigns every subtree a contiguous interval in preorder. One slot per node holds current and staged values, the decision, and exit and entry flags. A second vector holds the postorder indices for child-first selection. Preparation releases the traversal stack. Links remain frozen across stop and restart.

**Execution.** Require a prepared root for lifecycle and dispatch calls. Refuse nested operations on the same tree, including calls from callbacks. Reject dispatch while stopped or busy with `InactiveOrBusy`. Reject duplicate start and stop with `false`. Serialize access in the application. Parallel states represent logical concurrency and require no extra threads.

## 5. Execution contract

### Startup and shutdown

1. On start, compute the complete initial configuration. A preorder scan enters the root, follows one initial child per exclusive composite and expands every parallel region without recursion.
2. Publish the complete configuration before the first entry callback. Visit parents before children, processing sibling regions in registration order. Every entry callback can inspect its active peers.
3. On stop, capture history, exit active nodes in reverse entry traversal order, then publish the empty configuration. A normal restart chooses defaults. An explicit history restart can restore the saved configuration.

### One dispatch step

Keep one busy guard from selection through the last entry callback. Treat `handle()` as a read-only selector. C++ `const` alone cannot prevent mutation through an external reference, so document and test the rule. Guards must read stable application data. Do not write frames, post events or manipulate hardware during selection.

| Phase | Work | What callbacks can see |
|---|---|---|
| 1. Select | Traverse active children first. Visit all active parallel regions in registration order. Record declaring nodes and reactions. | The configuration before the event. |
| 2. Plan | Validate all selected requests, compute exit sets, resolve conflicts, stage history and compute the complete next configuration. | No action callbacks. |
| 3. Exit | Call each exiting node once, descendants first, with sibling regions in reverse order. | The old configuration. |
| 4. Act | Run the selected `on_transition()` or `on_handled()` once per surviving decision in registration order. | The old configuration and the event being processed. |
| 5. Publish and enter | Commit staged history and the full next configuration. Run entry actions from parents to children in registration order. | The complete new configuration. |

A child that consumes an event or requests a transition suppresses fallback to its ancestors **on that branch**. Continue selecting in every sibling region. Offer an event to the shared parallel parent once, only if every region declined it. If that parent declines, continue upward. A root that also declines yields `Unhandled`.

Return `Transitioned` if any transition executes, including a self-transition. Return `Handled` for consumption alone. Invalid requests fail the entire step with `InvalidTransition` before exits or effects. Incompatible reactions return `Conflict`. On either failure leave configuration, history and the queue unchanged. User callbacks are `noexcept`. No rollback of external I/O is possible once actions begin.

### Transition boundaries and conflicts

Use the state that returned `go()` as the **source**, even when an active descendant received the event first. Use the declared target to compute the boundary before expanding its defaults or history.

| Request | Behavior |
|---|---|
| External within an exclusive branch | Retain the deepest common proper ancestor of source and target. Exit the active branch below it. Enter the path to the target, then expand the target. If no proper ancestor exists, exit and reenter the root. |
| External self-transition | Exit and reenter the source, including its active descendants. Track exit and entry explicitly even when the active flags are identical before and after. |
| Local transition | Retain the declaring exclusive composite. Require a proper descendant target and replace the active branch below the source. Reject a local request from a leaf or parallel node. |
| Enter a descendant of a parallel node from outside | Follow the explicit path in the targeted region. Enter every other newly activated region through its defaults. |
| Transition inside one active region | Leave sibling regions untouched. If the retained boundary is a parallel node, replace only the affected region's branch. |
| Leave an enclosing parallel node | Include **all** active descendants of the exited parallel node in the exit set, including siblings of the source region. |
| Direct jump between sibling regions | Reject with `InvalidTransition`. Check for a shared parallel ancestor with source and target in different direct regions. Coordinate the regions by broadcast instead. |

**Conflict policy.** Combine independent reactions. Reject the entire event if two exit sets overlap, if one transition exits another selected handler's source, or if two plans select different children of the same exclusive node. Apply the source check to targetless handlers as well. Validate requests before testing conflicts. Never let child registration order silently choose a winner.

For example, if `Recording` requests `Previewing` and `Ready` requests `Off`, the second transition exits `Live` and both regions. Expect `Conflict`, no effects and both original leaves still active. Model a normal power-off by letting both regions decline `PowerOff` and handling it once on `Live`.

### Worked traces

**Parent handler.** With `Paused` and `Ready` active, `FinishClip` bubbles from `Paused` to `ClipSession`. Storage declines. Expect exactly this sequence.

```text
exit Paused
exit ClipSession
transition ClipSession -> Previewing
enter Previewing
```

The final leaves are `Previewing` and `Ready`. Storage receives the event but has no lifecycle callbacks for this transition.

**Parallel broadcast.** The [camera product](../examples/camera_product/camera_product.cpp) has two flat regions and no enclosing clip session.

| Step | Capture | Storage |
|---|---|---|
| Before `MediumRemoved` | Recording | Ready |
| Selection from the same snapshot | Request Previewing | Request Missing |
| Exit order | Second, exit Recording | First, exit Ready |
| Effect order | First, mark interruption and post `ClipInterrupted` | Second, post `StorageUnavailable` |
| Publication | Previewing | Missing |
| Entry order | First, enter Previewing | Second, enter Missing |
| Follow-up `ClipInterrupted` | Decline | Flag the clip for recovery |
| Follow-up `StorageUnavailable` | Disable clip control | Decline |

Broadcast each follow-up to the **whole active tree**. A state may ignore an event even when it generated it. The [application-owned FIFO](../examples/camera_product/broadcast.hpp) has four slots by default. Actions post through a shared context. The application drains the queue after dispatch returns and before accepting the next external event. Never call `dispatch()` recursively from an action.

The driver allows 16 follow-ups per external event. Overflow or an event cycle beyond this limit stops the drain and returns an empty optional. Already committed transitions stay committed. Call `reset()` to discard pending events and clear the failure flag before the next session.

### History

Record history only for composites being exited, including those exited by `stop()`. Stage updates before resolving history targets so an external reentry can use the configuration being left. A retained composite keeps its previous slot. A rejected plan must never change a slot.

| Entry mode | Exclusive target | Parallel target |
|---|---|---|
| Initial | Select the configured initial child and continue by defaults. | Enter all regions by defaults. |
| Shallow | Restore the remembered direct child and then use defaults. | All direct regions are active by definition. Enter each by defaults. |
| Deep | Follow remembered selections recursively, including nested parallel nodes. | Restore every region's saved branch recursively. |

Store a valid-history marker per composite and the remembered child for each exclusive composite. When history is missing, use defaults for the entire affected subtree. Reject history entry on a leaf. Support clearing one slot or the full subtree while idle between dispatches. Clearing does not change the active configuration. An ordinary `start()` always uses defaults.

The [history example](../examples/camera_hierarchical_history/) returns to `On` after leaving `Paused`. Initial entry reaches `Previewing`, shallow entry reaches `Recording`, and deep entry reaches `Paused`. The [parallel history test](../tests/tree_history_tests.cpp) checks that two nondefault leaves return together.

## 6. Implementation milestones

The [library](../CMakeLists.txt) exposes the state class, reactions and history options. The [test targets](../tests/CMakeLists.txt) register library checks under `hsm.tree_*`. Each [camera program](../examples/CMakeLists.txt) runs once and its output must match a [saved action trace](../tests/traces/).

| Stage | Implementation | Evidence |
|---|---|---|
| Structure | Register, validate and freeze the tree. | [Links, diagnostics, deep and wide trees](../tests/tree_structure_tests.cpp) |
| Flat execution | Select, consume, transition and reject reentry. | [Lifecycle and dispatch](../tests/tree_flat_tests.cpp) |
| Hierarchy | Implement parent fallback and local and external paths. | [Transition order and boundaries](../tests/tree_hierarchy_tests.cpp) |
| Orthogonality | Plan from a shared snapshot and publish the whole configuration. | [Independent regions and conflicts](../tests/tree_parallel_tests.cpp) |
| Broadcast | Dispatch queued events after each completed step. | [Delivery order and failure handling](../tests/tree_broadcast_tests.cpp) |
| History | Stage outgoing selections and restore one or all regions. | [Depth, clearing, retry and reentry](../tests/tree_history_tests.cpp) |
| Verification | Compare equivalent configurations and measure heap use. | [Sequence and allocation checks](../tests/tree_qualification_tests.cpp) |

## 7. Verification and acceptance

### Test strategy

Both Debug and Release passed 39 CTest cases with Visual Studio 2019 on Windows x64. The [test inventory](../tests/README.md#state-tree) lists 31 library cases across seven suites. The [trace runner](../tests/check_trace.cmake) checks the exit status and output of each of the seven cameras. The [flat detector example](../examples/moore_mealy/README.md) compares Moore and Mealy outputs against the same suffix test.

The flat test enumerates all 729 six-event sequences over `StartClip`, `FinishClip` and `FrameReady`. An independent Boolean recording flag and a frame counter determine the expected result, active states and cumulative frame count after each of the 4,374 events. Other tests cover reversed region order, inactive branches, conflicts, retry and callback visibility.

A test with a 128-node chain and 64 additional regions counted zero ordinary heap allocations after preparation across start, dispatch, invalid and conflicting events, stop, deep restart and clearing. Separate stress cases exercised 2,048 levels and a parallel root with 2,048 leaves. The [walkthrough](getting-started.md) and the two-state program from the [paper](../paper/hsm-cpp17.tex) were also built and run in a separate CMake project linked to `hsm::hsm`.

### Performance comparison

One local Release run used MSVC 19.29.30159 on Windows x64 with 100,000 iterations per operation and no trace output during timing. `sizeof(State<int>)` was 80 bytes. The two-state camera alternated start and finish events. Each dispatch averaged **64.1 ns**. The tree with its root and two leaves retained 408 heap bytes after setup and peaked at 648 bytes.

The other workloads use an exclusive chain or a parallel root with equal-length exclusive branches. Depth counts edges from the root. Timings are mean nanoseconds per operation. A cycle includes start and stop. External transitions reenter every active leaf. Local transitions run from each leaf's parent to that leaf.

| Shape | Nodes | Depth | Leaves | Retained bytes | Peak bytes | Cycle | Ignored | Handled | External | Local |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Exclusive chain | 33 | 32 | 1 | 5,055 | 8,639 | 856.0 | 254.5 | 212.0 | 388.1 | 392.5 |
| Two regions | 5 | 2 | 2 | 760 | 1,216 | 113.8 | 36.8 | 47.5 | 111.8 | 110.8 |
| Eight regions | 17 | 2 | 8 | 2,320 | 3,696 | 385.7 | 126.7 | 148.7 | 386.1 | 396.4 |
| Two nested branches | 9 | 4 | 2 | 1,128 | 1,856 | 201.4 | 55.6 | 58.2 | 122.4 | 127.5 |

The [benchmark](../tests/tree_qualification_tests.cpp) counts requested bytes through ordinary `operator new`, including vector capacity and temporary storage during setup. It excludes stack objects, allocator overhead and over-aligned requests. Timings depend on the machine, build and workload.

Dispatch scans the node table even for an unhandled event. With N nodes, R transition requests and maximum depth D, a valid plan takes O(N + R D) work outside callbacks. Each request walks parent links and the affected subtrees are disjoint. Budget for inactive nodes and temporary storage during preparation.

### Commands

Run from the repository root with the existing Visual Studio 2019 presets.

```powershell
cmake --preset vs2019
cmake --build --preset vs2019-debug
ctest --preset vs2019-debug --no-tests=error
cmake --build --preset vs2019-release
ctest --preset vs2019-release --no-tests=error
ctest --preset vs2019-debug -R '^hsm[.]tree_' --no-tests=error
ctest --preset vs2019-release -L camera-example --no-tests=error
./build/vs2019/tests/Release/hsm_test_tree_qualification.exe benchmark
```

The [CI workflow](../.github/workflows/ci.yml) covers Windows, Ubuntu and coverage reporting. Local Windows results above do not establish the status of a remote CI run.

<details>
<summary>Original design note</summary>

```text
I  have an idea to simplify the design.

I dont want all that hierarchical, flat , orthogonal classes

I want an elementary single class that is a state.
The state can a pointer to its root. and and a pointer to its childs.
This is for hierarchy. For product/orthogonality I would propose a
dynamic vector class member of states inside the state, that are like simulateneous one.
Advise
```

</details>
