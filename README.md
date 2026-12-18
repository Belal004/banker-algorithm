# Banker's Algorithm: Study Room Resource Manager

A C++17 implementation of Dijkstra's **Banker's Algorithm** for deadlock avoidance, wrapped in a small interactive simulator.

The scenario: four study groups compete for three shared resources in a library study room (**tables**, **laptop chargers**, **projectors**). Before granting any request, the program checks that the system would remain in a *safe state*, meaning there is still some order in which every group can finish.

## Features

- Safety check that returns a valid completion order (a *safe sequence*) or reports the state as unsafe
- Resource-request handling with four distinct outcomes: granted, denied because it exceeds the process's remaining need, denied because the resources are not free, or denied because it would lead to an unsafe state
- Refused requests leave the system state untouched (the request is tried on a copy first)
- Three built-in scenarios: `relaxed` (safe), `tight` (safe but with little slack), `unsafe` (potential deadlock)
- Interactive menu with validated input, plus a scripted `--demo` mode
- Unit tests with no external dependencies

## Build and run

Requires a C++17 compiler (g++ or clang++) and `make`.

```bash
make            # build to build/banker
make run        # interactive menu
make demo       # scripted demonstration
make test       # run the unit tests
```

Command-line options:

```text
./build/banker [--demo] [--scenario relaxed|tight|unsafe] [--help]
```

Without `make`:

```bash
g++ -std=c++17 -Iinclude src/*.cpp -o banker && ./banker
```

## How it works

For `n` processes and `m` resource types the system keeps:

| Structure | Meaning |
|-----------|---------|
| `Available` | free units of each resource |
| `Max` | the most each process may ever ask for |
| `Allocation` | what each process currently holds |
| `Need` | `Max - Allocation`, what each process may still ask for |

**Safety check.** Start with `Work = Available`. Repeatedly find an unfinished process whose `Need` fits within `Work`; assume it finishes and returns its allocation (`Work += Allocation`). If every process can be placed this way, the order found is a safe sequence. If not, the state is unsafe.

**Request check** for process `i` asking for `Request`:

1. `Request <= Need[i]`, otherwise the process exceeded its declared maximum.
2. `Request <= Available`, otherwise it has to wait.
3. Pretend to grant it, then run the safety check. Grant only if the resulting state is safe.

## Example run

```text
Case 2: denied, it would lead to an unsafe state

Request from P4: Tables=0, Chargers=1, Projectors=1
[DENIED]  Request denied: granting it would lead to an unsafe state
```

`make demo` walks through a safe state, an unsafe state, and four request cases (one granted, three denied for different reasons).

## Project layout

```text
include/bankers.hpp     algorithm interface
include/scenarios.hpp   built-in scenarios
src/bankers.cpp         algorithm implementation
src/scenarios.cpp       scenario data
src/main.cpp            interactive menu and demo
tests/test_bankers.cpp  unit tests
Makefile
```

## Possible extensions

- Load resources and processes from a file instead of hard-coded scenarios
- Support releasing resources when a process finishes
- Track request history and print a timeline
