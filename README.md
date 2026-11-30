# th08-solver-rl

A learning agent for 東方永夜抄 ～ Imperishable Night (TH08 1.00d, Japanese).
The goal is a reactive policy, trained with reinforcement learning on the
game running headless on Linux, that clears the game without a miss.

The agent acts from the current frame only, as a player sees it; it does not
search, look ahead, or read script internals. This follows the approach of
[th075-solver](https://github.com/N0zoM1z0/th075-solver) rather than the online
MPC of [th08-solver](https://github.com/N0zoM1z0/th08-solver); see
[docs/DESIGN.md](docs/DESIGN.md).

## Status

Scarlet Team, Easy, survival before score, on the headless Linux port of the
source reconstruction (November 30, 2026). Learned per-stage policies clear
Easy Stage 1 from the stage start in up to ~40% of runs and Stage 2 in
~20-25%; Stage 3 rarely; Stages 4A, 5 and Final A not yet. No complete run
yet. See [docs/RESULTS.md](docs/RESULTS.md), [docs/HANDOFF.md](docs/HANDOFF.md)
and [docs/ROADMAP.md](docs/ROADMAP.md).

## Requirements

- Your own TH08 1.00d installation (`th08.exe` SHA-256
  `330fbdbf58a710829d65277b4f312cfbb38d5448b3df523e79350b879213d924`). Game
  data stays outside the repository: `_reference/` is ignored.
- CMake 3.16+, a C++17 compiler, and SDL2, SDL2_image, SDL2_ttf and Fontconfig
  development files (the imported port links them; nothing is displayed).

## Layout

| Path | Contents |
| --- | --- |
| `third_party/th08/` | Linux port of the TH08 reconstruction with th08-solver's headless session (MIT) |
| `env/` | Environment programs built on the headless session |
| `retail_host/` | Experimental native host for the retail executable ([docs/RETAIL_HOST.md](docs/RETAIL_HOST.md)) |
| `docs/` | Design notes and roadmap |
| `_reference/` | Local game data and reference clones (ignored) |

## Build

```sh
cmake -S . -B build/rel -DCMAKE_BUILD_TYPE=Release
cmake --build build/rel --parallel 8
build/rel/th08_smoke path/to/th08.dat 0 2 1   # Easy, Scarlet Team, seed 1
```
