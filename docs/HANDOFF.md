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
| Easy route | with the shield and the anti-trap rule (observation 14): 196 of 240 complete no-miss, no-bomb runs (81.7%, V026), Stages 1-5 all 240/240, Final A 82%. Shield only: 77.5% (V019); pure RL: 12.1% (V020). Replays verified on retail `th08.exe` (some hit the retail host's desync). See [RESULTS.md](RESULTS.md) |
| Normal route | with the shield and the anti-trap rule: 83 of 240 complete runs (34.6%, V025; Final A 42% is the barrier). Shield only: 70 of 480 (14.6%, V023-V024); Final A (34-40%) and 4A (49-61%) are the barriers; in Normal 4A the shielded misses come with no clear action left (cornered earlier). Easy members on Normal: 2 of 120 with the shield, none without (V021/V022) |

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
10. The per-action clearance (observation 9-11: each action held 24
    frames, bullets with their turning, lasers, enemies) was the largest
    single gain; the contact penalty teaches the policy to use it away from
    where it trained. Check forecasts with `th08_play --forecast-check`.
11. Train the later stages one network per stage from practice starts, with
    long rewinds (`rewinds = 30`; the worker keeps each resume point as a
    snapshot) so the chains reach and repeat the last cards. Long rewinds
    did not help the chained Stages 1-3 (E043).
12. Sampled training numbers (T 1) say little about T 0.5: later
    checkpoints often got worse at T 0.5 while the logs held (E039, E040,
    E043). Compare checkpoints with `scripts/stage_eval.py` (practice) or
    `scripts/route_eval.py --stages 3` on 60-120 seeds; a learning rate of
    1e-4 kept later Final A checkpoints from collapsing (E044).
13. Inputs that differ between practice and story runs hurt the members
    trained in practice: lives and bombs (fixed in observation 12, V012).
    Dump the scalars at stage starts with `TH08_DUMP_SCALARS=1 th08_play`.
14. Parallel `th08_play` processes need their own working directories (the
    scripts do it); sharing one corrupts th08.cfg / score.dat and aborts
    some of them with a double free.
19. Grazing kills through forecast errors: `--shield-margin 2` prefers
    actions keeping 2 px from every hazard over 8 frames (held out: Normal
    Final A 51 -> 77/120, Easy Final A 101 -> 108, Normal 4A 106 -> 114).
18. Being cornered: on Normal the shielded misses came with no clear action
    left. Observation 14 adds per-action escapes (two-segment forecasts);
    `--anti-trap` rules out actions without escapes when others have some
    (Normal 4A held out 70/120 -> 106/120, Final A 50 -> 62; Easy Final A
    103 -> 97, within noise).
17. Inputs act one frame late: the clearance's first frame must move the
    player by the previous action (observation 13). Ignoring it cost about
    half of the shielded Final A clears (49/120 -> 94/120 held out).
16. The shield (decided with the owner: a general rule on screen-visible
    hazards, acceptable; beware of overfitting it): `apply_shield` in
    env/obs.cpp, `--shield K` for th08_play / stage_eval / route_eval and
    `[env] shield = K` for training (workers mask before sampling, the PPO
    update masks the same actions via `ppo.shield_mask`). Choose K on other
    seeds than the evaluation's.
15. Verify replays on the retail executable (`build/retail_host/th08replay`
    with the replay staged as `replay/th8_01.rpy`) and with
    `th08_replay_check`; some replays desync on the retail host as some
    human ones do (V014: 2 of 9).

## Next steps

1. Current members (V014, 3.75% complete runs): E041 final (Stages 1-3),
   E039 it75 (4A), E042 it50 (Stage 5), E044 it75 (Final A); exported
   policies in `run/bundle5/` (not tracked; export with
   `ActorCritic.load_expanding` + `export`). Evaluate the route with
   `scripts/route_eval.py s123.bin --member 3=4a.bin --member 5=s5.bin
   --member 6=fa.bin --seeds A-B --temperature 0.5`.
2. Losses per stage in V014: 4A 59 of 240 runs, Stage 2 49, Stage 3 35,
   Final A 31 (19 of 34 misses in its last card, spell 143), Stage 5 30.
3. Ideas not tried yet: start episodes at a chosen card (a pool of
   mid-stage snapshots) to train the last cards directly; a larger
   network; Normal difficulty and the other teams once Easy is reliable.
4. Play the replays under Wine as well (so far: port and native retail host).
