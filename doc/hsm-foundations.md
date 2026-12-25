<!-- Copyright (c) 2026 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# HSM foundations

A state machine models how a reactive system responds to events. Its **state** represents the current operating mode. An **event** can trigger a **transition** to another mode or an action within the current mode. A hierarchical state machine (HSM) groups related modes so they can share event handling and resource lifetimes.

## The paper that introduced statecharts

Harel shows how hierarchy, concurrency, and communication give state diagrams a compact way to describe complex reactive systems.

David Harel, *Statecharts: A Visual Formalism for Complex Systems*.
*Science of Computer Programming*, 8(3), 231–274 (1987).
[Read the paper](<https://doi.org/10.1016/0167-6423(87)90035-9>)

## A flat state machine as a graph

A transition graph is a directed graph whose vertices are states and whose labeled edges describe transitions. An edge such as `Recording → Paused` labeled `Pause` means that the `Pause` event can move the camera from `Recording` to `Paused`. A transition can also have a **guard**, a condition that must hold for the edge to be taken.

```mermaid
stateDiagram-v2
    direction LR
    [*] --> Previewing
    Previewing --> Recording: StartClip
    Recording --> Paused: Pause
    Paused --> Recording: Resume
    Recording --> Previewing: FinishClip
    Paused --> Previewing: FinishClip
```

The initial marker points to `Previewing`. The `Pause` and `Resume` edges create a cycle. The model declares `FinishClip` twice because each flat state defines its own outgoing edges. An event can also be consumed without traversing an edge. For example, `FrameReady` can write a frame while the camera stays in `Recording`.

## The hierarchy is a containment tree

A **composite state** contains child states. A **leaf state** has no children. The tree below groups `Recording` and `Paused` under `ClipSession`, with `On` at the top. Each arrow shows containment from parent to child.

```mermaid
flowchart TD
    On["On (root)"] --> Previewing
    On --> ClipSession
    ClipSession --> Recording
    ClipSession --> Paused
```

In an **exclusive** hierarchy, each active composite has exactly one active child. If the active leaf is `Paused`, the active configuration is `On → ClipSession → Paused`. Storing `Paused` and walking its parent links recovers the whole active path. The project stores each state's parent and each composite's initial child in its [topology table](../code/lib/hsm/topology.hpp).

## How a statechart combines both graphs

A hierarchical statechart shows containment with nested boxes and transitions with labeled arrows. The initial markers select `Previewing` inside `On` and `Recording` inside `ClipSession`. `FinishClip` is declared once on the boundary of `ClipSession` and applies from either active child.

```mermaid
stateDiagram-v2
    state On {
        state ClipSession {
            [*] --> Recording
            Recording --> Paused: Pause
            Paused --> Recording: Resume
        }
        [*] --> Previewing
        Previewing --> ClipSession: StartClip
        ClipSession --> Previewing: FinishClip
    }
```

The **containment tree** tells the machine where to look for a handler and which states are active together. The **transition graph** tells it where a handler wants to go. With `Paused` active, the dispatcher offers `FinishClip` to `Paused` first. If `Paused` leaves it unhandled, the dispatcher follows its parent link and finds the transition on `ClipSession`.

### Entry, exit, and transition actions

The machine calculates which ancestor stays active. It exits from the old leaf up to that ancestor, runs the transition action on the state that declared it, and enters the target path from top to bottom. A composite target follows its initial-child links to a leaf on ordinary entry.

| Event and active leaf | Declared transition | Ancestor that stays active | Execution order |
|---|---|---|---|
| `StartClip` in `Previewing` | `Previewing → ClipSession` | `On` | Exit `Previewing`, run the transition action, enter `ClipSession`, then enter `Recording` |
| `Pause` in `Recording` | `Recording → Paused` | `ClipSession` | Exit `Recording`, run the transition action, enter `Paused` |
| `FinishClip` in `Paused` | `ClipSession → Previewing` | `On` | Exit `Paused`, exit `ClipSession`, run the session's transition action, enter `Previewing` |

`ClipSession` can open a file on entry and close it on exit. The file stays open during `Pause` and `Resume` because those transitions stay within the session. For a transition declared by `ClipSession` to one of its own descendants, the library's **external** transition exits and reenters `ClipSession`, while a **local** transition keeps it active. The [hierarchical camera example](../code/examples/camera_hierarchical/camera_hierarchical.cpp) records the action order for `StartClip`, `Pause`, and `FinishClip`.

## History

A composite can remember its last active child when it exits. Consider the camera after it powers off while `Paused` is active. `On` remembers `ClipSession`, and `ClipSession` remembers `Paused`. Different entry modes use different parts of that information.

| Entry into `On` | Active path after entry |
|---|---|
| Ordinary entry | `On → Previewing` |
| Shallow history | `On → ClipSession → Recording` |
| Deep history | `On → ClipSession → Paused` |

Shallow history restores the remembered immediate child and follows its ordinary initial entry. Deep history follows remembered children down the hierarchy. With no saved configuration, history entry in the example follows the initial links. [Camera history example](../code/examples/camera_hierarchical_history/camera_hierarchical_history.cpp)

## Orthogonal regions and broadcast events

### Region and product graphs

An **orthogonal composite** can have several active regions at the same time. A camera might track `Capture` and `Storage` independently. Its configuration can be written as a tuple such as `(Recording, Ready)`, with one active leaf from each region. The regions can still coordinate. For example, capture can check that storage is `Ready` before it takes a `StartClip` transition.

The divider in the statechart separates the capture and storage regions. Their initial states are `Previewing` and `Missing`.

```mermaid
stateDiagram-v2
    state CameraProduct {
        [*] --> Previewing
        Previewing --> Recording: StartClip [storage is Ready]
        Recording --> Previewing: MediumRemoved
        --
        [*] --> Missing
        Missing --> Ready: MediumInserted
        Ready --> Missing: MediumRemoved
    }
```

The same behavior has three reachable configurations when drawn as a flat product graph. The `StartClip` guard requires ready storage, and removing the medium while recording changes both regions in one step. Together these rules keep `(Recording, Missing)` unreachable.

```mermaid
stateDiagram-v2
    direction LR
    state "(Previewing, Missing)" as PreviewMissing
    state "(Previewing, Ready)" as PreviewReady
    state "(Recording, Ready)" as RecordingReady
    [*] --> PreviewMissing
    PreviewMissing --> PreviewReady: MediumInserted
    PreviewReady --> RecordingReady: StartClip
    PreviewReady --> PreviewMissing: MediumRemoved
    RecordingReady --> PreviewMissing: MediumRemoved
```

### Growth of the flat product

A flat enumeration of the whole system needs a state for each reachable combination of region states. With $n$ independent two-state regions, there can be $2^n$ combinations. Orthogonal regions let each region describe its own states and transitions while keeping these combinations implicit in the model. Harel discusses this growth on page 243 of the paper linked above.

```mermaid
xychart-beta
    title "Combined configurations for independent two-state regions"
    x-axis "Number of regions" [1, 2, 3, 4, 5, 6, 7, 8]
    y-axis "Combined configurations" 0 --> 300
    line [2, 4, 8, 16, 32, 64, 128, 256]
```

The plot assumes every combination is reachable. Constraints between regions can reduce the count, as in the camera product graph above.

### Dispatch and queued broadcasts

A **broadcast event** can be offered to multiple regions. In this project's orthogonal product, all regions select from the same pre-event configuration. Starting at `(Recording, Ready)`, `MediumRemoved` selects both transitions before any effects run. The effects post `ClipInterrupted` and `StorageUnavailable` to the application's queue, and the product publishes `(Previewing, Missing)` before running the entry actions.

```mermaid
sequenceDiagram
    participant App as Application
    participant Product as Camera product
    participant Capture
    participant Storage
    participant Queue as Event queue

    App->>Product: Dispatch MediumRemoved
    Product->>Capture: Select from (Recording, Ready)
    Capture-->>Product: Target Previewing
    Product->>Storage: Select from (Recording, Ready)
    Storage-->>Product: Target Missing
    Product->>Capture: Exit Recording, then run its effect
    Capture->>Queue: Post ClipInterrupted
    Product->>Storage: Run transition effect
    Storage->>Queue: Post StorageUnavailable
    Note over Product,Storage: Publish (Previewing, Missing), then enter
    Product-->>App: Dispatch complete
    loop Drain in posting order
        App->>Queue: Take next event
        Queue-->>App: Queued follow-up
        App->>Product: Dispatch follow-up
        Product->>Capture: Offer follow-up
        Product->>Storage: Offer follow-up
        Product-->>App: Dispatch complete
    end
```

Both follow-ups see the updated configuration. Storage handles `ClipInterrupted` in `Missing` to flag the clip for recovery. Capture handles `StorageUnavailable` in `Previewing` to disable clip controls. [Orthogonal camera example](../code/examples/camera_product/camera_product.cpp)

The [project paper](../paper/single_active_leaf_hsm.tex) describes the transition algorithm, the C++ implementation, and the cost of storing and traversing these models.
