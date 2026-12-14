# Core Relay (CS-250 Lab 12)

Raylib puzzle: plan routes for three robots (BFS), run their FIFO command queues
one tick at a time, and deliver the core by tick 12. Levels can also be generated
from a seed with an iterative-DFS maze.

## Files

| File | What it does |
|---|---|
| `include/relay_core.hpp`, `src/relay_core.cpp` | Board, BFS `findPath`, plans and queues, `stepTick`, DFS maze, level generator (no raylib) |
| `src/console_tests.cpp` | Console checks: Task 1 checkpoint, Task 4 traces, repair, additional checks, Tasks 5 and 6 |
| `src/warmup.cpp` | Raylib warm-up: 5x5 practice grid with Step / Run / Pause |
| `src/main.cpp` | The game window (Tasks 7-9) |
| `include/relay_support.hpp`, `src/relay_support.cpp` | Instructor helpers (unchanged) |
| `traces/` | Real output: console run, game window event log, warm-up log |

## Build

CMake 3.16+, a C++17 compiler and raylib 5.5.

```sh
cmake -S . -B build -DRELAY_RAYLIB_SOURCE_DIR="C:/path/to/raylib-5.5"
cmake --build build --config Debug
```

(If raylib is installed as a CMake package, leave out `-DRELAY_RAYLIB_SOURCE_DIR` or use `-DCMAKE_PREFIX_PATH`.)
On Visual Studio the programs are in `build\Debug\`.

## Run

- `core_relay` - the game. Click a robot, then click a destination to add a BFS route. Wait / Clear plan edit the selected robot.
  Run, Pause, Step, Reset control playback. Type a seed and press Generate for a new level, then Replay plan loads its winning plan.
- `relay_console` - prints all traces; it asks for a seed at the end (the report uses 545589).
- `relay_warmup` - the practice grid.
