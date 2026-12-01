# th08-solver-rl

A learning agent for 東方永夜抄 ～ Imperishable Night (TH08 1.00d, Japanese).
A reactive policy, trained with reinforcement learning (PPO) on the game
running headless on Linux, plays the route Stage 1, 2, 3, 4A, 5, Final A
with Scarlet Team and aims to clear it without a miss or a bomb.

The policy acts on the current frame as a player sees it: no search over
game futures, no RNG, no script state. Its observation includes a short
per-action forecast that extrapolates the motion visible on screen (bullet,
laser and enemy velocities and turning), and a hand-written safety rule, the
shield, masks actions that forecast predicts to be fatal. This follows
[th075-solver](https://github.com/N0zoM1z0/th075-solver) rather than the
online MPC of [th08-solver](https://github.com/N0zoM1z0/th08-solver); see
[docs/DESIGN.md](docs/DESIGN.md).

## Status (December 1, 2026)

Complete no-miss, no-bomb runs from Stage 1 to the Final A clear, on seeds
never used for training or tuning, temperature 0.5, shield 3 + anti-trap +
2 px margin (Easy and Normal with observation 14; observation 15 changed no
Easy or Normal episode on the regression seeds). Lunatic: clears from each
stage start (Stage 1 a story run, later stages practice), 60 selection
seeds each:

| Difficulty | Complete runs | Per stage (1 / 2 / 3 / 4A / 5 / Final A) | Record |
| --- | --- | --- | --- |
| Easy | 211 / 240 (87.9%) | 100 / 100 / 100 / 100 / 100 / 88% | V028 |
| Normal | 119 / 240 (49.6%) | 100 / 99.6 / 98 / 90 / 95 / 59% | V027 |
| Lunatic | not yet run as a route | 98 / 98 / 83 / 73 / 93 / 38% from stage starts | L001 |
| Hard | not started | | |

Without the shield (the policy alone) Easy completes 12.1% (V020). Random
replays of complete runs play back identically on the retail `th08.exe`
(`experiments/V0xx/replays/`). Details: [docs/RESULTS.md](docs/RESULTS.md);
how to continue: [docs/HANDOFF.md](docs/HANDOFF.md).

## Requirements

- Your own TH08 1.00d installation (`th08.exe` SHA-256
  `330fbdbf58a710829d65277b4f312cfbb38d5448b3df523e79350b879213d924`). Game
  data stays outside the repository: `_reference/` is ignored; the programs
  read `_reference/game/th08/th08.dat`.
- CMake 3.16+, a C++17 compiler, and SDL2, SDL2_image, SDL2_ttf and Fontconfig
  development files (the imported port links them; nothing is displayed).
- Python 3.11+ with PyTorch (CPU) and NumPy in `.venv/` for training.

## Layout

| Path | Contents |
| --- | --- |
| `third_party/th08/` | Linux port of the TH08 reconstruction with th08-solver's headless session (MIT) |
| `env/` | worker, `th08_play` (one traced episode), observation and shield |
| `th08rl/` | PPO trainer |
| `scripts/` | stage and route evaluation, checkpoint export, run control |
| `configs/` | experiment configs; records in `experiments/` (`index.tsv`, notes, replays) |
| `policies/` | the route members per difficulty (checkpoints) and `members.toml` |
| `retail_host/` | native host for the retail executable, used to verify replays ([docs/RETAIL_HOST.md](docs/RETAIL_HOST.md)) |
| `docs/` | design, results, roadmap, handoff |
| `_reference/` | local game data and reference clones (ignored) |

## Build and play

```sh
cmake -S . -B build/rel -DCMAKE_BUILD_TYPE=Release
cmake --build build/rel --parallel 8
# export the Normal members and print the route evaluation command
.venv/bin/python scripts/export_bundle.py normal
# one traced Normal run with a replay of it
build/rel/th08_play _reference/game/th08/th08.dat run/bundle/normal/E053-it75.bin \
  --member 3=run/bundle/normal/E056-it75.bin --member 5=run/bundle/normal/E054-final.bin \
  --member 6=run/bundle/normal/E055-it75.bin --stages 6 --difficulty 1 --seed 1 \
  --decision-frames 1 --max-frames 400000 --sample --temperature 0.5 \
  --shield 3 --anti-trap --shield-margin 2 --replay-out normal-seed1.rpy
```

Run `th08_play` from a scratch directory (it writes `th08.cfg` and
`score.dat` into its working directory).
