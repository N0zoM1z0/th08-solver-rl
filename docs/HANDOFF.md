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
| Easy Stage 1 | not cleared yet: E001 survives about 9,000 frames without shooting the boss; E002 (boss damage reward) stays near-uniform; E003 (danger shaping, entropy 0.001) running |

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
| `env/protocol.hpp`, `th08rl/protocol.py` | record and message layouts (protocol 5); keep both in step |
| `env/obs.cpp` | observation (648 values) and danger potential |
| `env/worker.cpp` | episodes as forked processes, fresh seeded session each; optional rewinds after misses |
| `env/play.cpp` | `th08_play`: one traced episode with a policy |
| `th08rl/train.py`, `ppo.py`, `pool.py`, `model.py`, `evaluate.py` | trainer |
| `configs/` | experiment configs; `experiments/` notes and `index.tsv` |
| `retail_host/` | retail exe host experiment (80/108 corpus replays), see [RETAIL_HOST.md](RETAIL_HOST.md) |

## Commands

```sh
cmake -S . -B build/rel -DCMAKE_BUILD_TYPE=Release && cmake --build build/rel --parallel 8
.venv/bin/python -m th08rl.train configs/<config>.toml
.venv/bin/python -m th08rl.evaluate runs/<run>/checkpoints/<it>.pt --episodes 60 [--greedy]
build/rel/th08_play _reference/game/th08/th08.dat <policy.bin> --seed 1 --every 300
```

The venv needs torch from the CPU index with PyPI as fallback:
`pip install torch --index-url https://download.pytorch.org/whl/cpu --extra-index-url https://pypi.org/simple`.

## Lessons so far

1. Survival reward alone teaches dodging but not shooting: the boss then
   times out card by card and the agent dies in late cards (E001).
2. With misses in only ~15 of 61k decisions per batch, an entropy bonus of
   0.01 keeps the policy near uniform (E002); the result is a bottom-edge
   random walk (th08_play traces).
3. `pkill -f <pattern>` from a shell whose command line contains the
   pattern kills that shell too; stop a run by the trainer's pid.
4. Session creation writes `th08.cfg` and `score.dat` into the working
   directory: run programs from `run/` or a worker directory.

## Next steps

1. Judge E003 (danger shaping, low entropy). If survival or boss damage
   stalls, start E004 with rewinds (`env.rewinds = 3`): episodes restart
   from a snapshot shortly before each miss, which multiplies the miss
   samples in hard sections.
2. Once Easy Stage 1 clears reliably, train stage-start episodes for every
   Easy stage, then complete runs (`env.stages = 6`).
3. Export replays of cleared runs and check one on retail under Wine.
