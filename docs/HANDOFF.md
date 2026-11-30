# Handoff

State of the project for the next session: what exists, how to work here,
what was learned, and what comes next. Updated November 30, 2026.

## Goal and status

A reactive policy, trained with PPO, that clears TH08 without a miss.
Agreed scope ([ROADMAP.md](ROADMAP.md)): Scarlet Team, Easy first, survival
before score, at most 16 CPU cores.

| Item | Status |
| --- | --- |
| Simulator | headless Linux port (`third_party/th08`), ~30,000-50,000 frames/s per core at Stage 1 |
| Pipeline | worker (`env/worker.cpp`) + PPO trainer (`th08rl/`) run end to end; about 2 s per 61,440-decision iteration on 15 workers |
| Easy Stage 1 | E006: ~10% of stage-start episodes clear (sampled policy); first clear replay verified on the port and the retail host (`experiments/E006/replays/`) |
| Easy route | per-stage members, per-frame decisions: Stage 1 ~57%, Stage 2 ~37% (practice), Stage 3 ~20% at T 0.5; 4A, 5, Final A not cleared; complete runs 0/60 (V005). Members trained from practice starts meet much lower power in real runs; E024 trains Stages 1-3 as one story run. See [RESULTS.md](RESULTS.md) |

## Owner's conventions

- Chat in Chinese; code, comments, docs and commit messages in English.
- Commit and push often to `main`; no trailers, nothing mentioning the
  assistant in commits or files.
- At most 16 cores for training and evaluation together; watch
  `MemAvailable`. The host is shared and often heavily loaded (load 60-100
  on 64 cores), which slows the PPO update.
- Never commit `_reference/` (game data, reference clones) or `runs/`.

## Where things are

| Path | Contents |
| --- | --- |
| `env/protocol.hpp`, `th08rl/protocol.py` | record and message layouts (protocol 9); keep both in step |
| `env/obs.cpp` | observation (782 values: bullets, bodies, lasers, enemies, items, per-action clearance) and danger potential |
| `env/worker.cpp` | episodes as forked processes, fresh seeded session each; optional rewinds after misses |
| `env/play.cpp` | `th08_play`: one traced episode with a policy; `--trace FRAME` prints every later decision (action probabilities, nearest bullets, clearance, boss, items) |
| `th08rl/train.py`, `ppo.py`, `pool.py`, `model.py`, `evaluate.py` | trainer |
| `configs/` | experiment configs; `experiments/` notes and `index.tsv` |
| `retail_host/` | retail exe host experiment (80/108 corpus replays), see [RETAIL_HOST.md](RETAIL_HOST.md) |

## Commands

```sh
cmake -S . -B build/rel -DCMAKE_BUILD_TYPE=Release && cmake --build build/rel --parallel 8
.venv/bin/python -m th08rl.train configs/<config>.toml
.venv/bin/python -m th08rl.evaluate runs/<run>/checkpoints/<it>.pt --episodes 60 [--greedy]
build/rel/th08_play _reference/game/th08/th08.dat <policy.bin> --seed 1 --every 300 [--replay-out x.rpy]
```

The venv needs torch from the CPU index with PyPI as fallback:
`pip install torch --index-url https://download.pytorch.org/whl/cpu --extra-index-url https://pypi.org/simple`.

## Lessons so far

1. Survival reward alone teaches dodging but not shooting: the boss then
   times out card by card and the agent dies in late cards (E001).
2. With misses in only ~15 of 61k decisions per batch, an entropy bonus of
   0.01 keeps the policy near uniform (E002); the result is a bottom-edge
   random walk (th08_play traces).
3. Stop a run with `scripts/stop_run.sh configs/<config>.toml`, which matches
   the trainer's exact command line and waits until it is gone. `pkill -f`
   and `pgrep -f` also match the invoking shell (its command line contains
   the pattern): one attempt killed the shell, another missed the trainer
   and left two runs on the machine. For "is it still running" checks (wait
   loops, monitors) use `scripts/run_alive.sh configs/<config>.toml`; a
   `pgrep -f` loop matches itself and never ends.
4. Session creation writes `th08.cfg` and `score.dat` into the working
   directory: run programs from `run/` or a worker directory.
5. Dialogue advances only on fresh Shoot presses; with Shoot held, Stage 1's
   pre-boss dialogue took ~6,500 frames. `frame_input` taps Shoot during
   dialogue (E003 notes).
6. Trace episodes with `th08_play` before tuning rewards: the dialogue stall
   and the bottom-edge wandering were both obvious there and invisible in
   the training curves.
7. Decide every frame for dense patterns: focused speed is 2.3 px/frame, so
   2-frame decisions move ~4.6 px and miss 2-3 px gaps (E011 -> E012).
8. Once a policy is decisive, greedy play beats sampling: E013 iteration 72
   on Stage 4A seeds 501-516 lived 10,029 frames greedy vs 6,804 sampled.
   Training logs report sampled play; evaluate members greedy as well.
   But greedy repeats any mistake in seed-independent sections (V003: 7 of
   12 Stage 5 runs missed at frame 1,558); sampling at temperature ~0.5
   was best there (`--sample --temperature 0.5`).
9. Look at the decisions before a miss (`th08_play --trace`), not only at
   the miss: E024 walked into a lone slow bullet with probability 1.00
   while chasing an item, which pass rates alone never showed (E025).

## Next steps

1. Follow E024 (chained Stages 1-3). The power deficit (~35 of 128 after
   Stage 1 against ~115 for humans) comes from never visiting the top of
   the screen, where items are collected; neither a power reward nor items
   in view nor imitation (as tried) changed it. Options: a curriculum that
   starts episodes with the player high on the screen, a reward for the
   game's item collection, or chained training that simply copes with low
   power. Scarlet's route is 1, 2, 3, 4A, 5, Final A (indices 0, 1, 2, 3, 5, 6).
2. Complete-run evaluation of the bundle: `scripts/route_eval.py
   <default.bin> --member 2=<stage3.bin> ... --temperature 0.5`; single
   stages: `scripts/stage_eval.py <policy.bin> --stage N --temperature 0.5`.
   Evaluation runs need their own working directories (the scripts do it).
3. Behaviour cloning (B001) is available as a tool; alone it plays poorly.
4. Check exported replays on retail under Wine as well (so far: port and
   retail host).
