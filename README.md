# th08-solver-rl

A learning agent for 東方永夜抄 ～ Imperishable Night (TH08 1.00d, Japanese).
The goal is a reactive policy, trained with reinforcement learning on the
retail game running natively on Linux, that clears the game without a miss.

The agent acts from the current frame only, as a player sees it; it does not
search, look ahead, or read script internals. This follows the approach of
[th075-solver](https://github.com/N0zoM1z0/th075-solver) rather than the online
MPC of [th08-solver](https://github.com/N0zoM1z0/th08-solver); see
[docs/DESIGN.md](docs/DESIGN.md).

## Status

Design agreed (November 30, 2026): Scarlet Team, Easy first, survival before
score. Next: the native host. See [docs/ROADMAP.md](docs/ROADMAP.md).

## Requirements

- Your own TH08 1.00d installation (`th08.exe` SHA-256
  `330fbdbf58a710829d65277b4f312cfbb38d5448b3df523e79350b879213d924`). Game
  data stays outside the repository: `_reference/` is ignored.
- The source reconstruction (github.com/N0zoM1z0/th08) for addresses and
  field offsets.
- gcc with 32-bit support (`gcc -m32`).

## Layout

| Path | Contents |
| --- | --- |
| `docs/` | Design notes and roadmap |
| `_reference/` | Local game data and reference clones (ignored) |
