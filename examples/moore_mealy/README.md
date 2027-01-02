<!-- Copyright (c) 2027 Felix Tsipis -->
<!-- SPDX-License-Identifier: MIT -->

# Moore and Mealy sequence detectors for `101`

Both machines output `1` each time the last three input bits are `101`. Matches can overlap, so `10101` produces two detections.

[moore_mealy.cpp](moore_mealy.cpp) sends the same bits to two independent flat HSMs. Each has one exclusive root and no nested groups. The root is omitted from the state counts.

The default input `10110101` contains matches ending at positions **3, 6 and 8**. The last two matches share a bit.

| Bit position | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Input | 1 | 0 | 1 | 1 | 0 | 1 | 0 | 1 |
| Moore after dispatch | 0 | 0 | 1 | 0 | 0 | 1 | 0 | 1 |
| Mealy on transition | 0 | 0 | 1 | 0 | 0 | 1 | 0 | 1 |

## Moore model

The four leaf states carry the output. The labels in parentheses show the output while each state is active.

```mermaid
stateDiagram-v2
    state "Idle (0)" as Idle
    state "One (0)" as One
    state "OneZero (0)" as OneZero
    state "Detected (1)" as Detected
    [*] --> Idle
    Idle --> Idle: 0
    Idle --> One: 1
    One --> One: 1
    One --> OneZero: 0
    OneZero --> Idle: 0
    OneZero --> Detected: 1
    Detected --> OneZero: 0
    Detected --> One: 1
```

The [Moore detector](moore/detector.hpp) reads `_detected.is_active()`. Its initial output is zero. The output remains high after a match until the next input leaves `Detected`.

## Mealy model

The three leaf states remember the longest useful prefix of `101`. Each edge shows `input / output`.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Idle: 0 / 0
    Idle --> One: 1 / 0
    One --> One: 1 / 0
    One --> OneZero: 0 / 0
    OneZero --> Idle: 0 / 0
    OneZero --> One: 1 / 1
```

The [Mealy detector](mealy/detector.hpp) clears the previous pulse before dispatch. Only the [OneZero transition action](mealy/one_zero.hpp) sets the pulse when it receives `1`. The destination `One` remembers that this bit might start the next match. Before the first input the trace shows a dash for the Mealy output.

Both machines use [Idle](idle.hpp) and [One](one.hpp) with separate state instances. Their self-loops consume the bit with `Reaction::handled()` and keep the leaf active without reentry.

## Build and run

From the repository root, use a single-configuration generator on Linux.

```sh
cmake -S examples/moore_mealy -B build/detector -DCMAKE_BUILD_TYPE=Release
cmake --build build/detector
./build/detector/moore_mealy 10101
```

With Visual Studio on Windows, run

```powershell
cmake -S examples/moore_mealy -B build/detector
cmake --build build/detector --config Release
.\build\detector\Release\moore_mealy.exe 10101
```

Omit the argument for the default input. Each row shows the state before and after one bit and the corresponding output. For `10101` both machines report matches at steps 3 and 5.

Each run also checks all 2,047 binary strings of length zero through ten, including empty input, repeated bits, incomplete patterns and overlaps. A direct suffix comparison checks both outputs independently at every step. Exit status is zero on success, one on a failed check and two for invalid command-line input.
