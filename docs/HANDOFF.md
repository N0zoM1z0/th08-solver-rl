# Handoff

State of the project for the next session: what exists, how to work here,
what was learned, and what comes next. Updated December 1, 2026.

## Goal and status

A reactive policy, trained with PPO, that clears TH08 (Scarlet Team, route
1, 2, 3, 4A, 5, Final A) without a miss or a bomb. Agreed scope:
[ROADMAP.md](ROADMAP.md); numbers: [RESULTS.md](RESULTS.md).

| Item | Status |
| --- | --- |
| Simulator | headless Linux port (`third_party/th08`), ~30,000-50,000 frames/s per core at Stage 1 without the observation |
| Training | worker (`env/worker.cpp`) + PPO (`th08rl/`); ~9-11 s per 61,440-decision iteration on 8 workers, 10M steps in ~25-30 min |
| Easy | 211/240 complete runs (87.9%, V028), shield 3 + anti-trap + 2 px margin; pure RL 12.1% (V020) |
| Normal | 119/240 (49.6%, V027); Final A (59%) is the barrier |
| Lunatic | members trained for Final A (E058 it100: 23/60 from the stage start, from 0/60) and Stages 1-3 (E061 it100: Stage 3 50/60, from 39/60); no route evaluation yet |
| Replays | random complete runs verified on the retail `th08.exe` (native host) and the port checker |

## Owner's conventions

- Chat in Chinese; code, comments, docs and commit messages in English.
- Commit and push often to `main`; no trailers, nothing mentioning the
  assistant in commits or files.
- At most 16 cores for training and evaluation together; watch
  `MemAvailable`. The host is shared and often heavily loaded. The split
  that works: training with 8 workers (`steps_per_worker = 7680`, the
  usual 61,440-step batch) and evaluation with 7 jobs.
- Never commit `_reference/` (game data, reference clones) or `runs/`.
  The route members live in `policies/` (checkpoints, ~2 MB each).
  Local `runs/` keeps each run's `config.toml` and `log.csv`, and
  checkpoints only from E052 on (cleaned December 2, 2026).

## Where things are

| Path | Contents |
| --- | --- |
| `env/protocol.hpp`, `th08rl/protocol.py` | record and message layouts and the observation layout (protocol 15, 800 values); keep both in step |
| `env/obs.cpp` | observation (scalars, bullets, density grid, bodies, lasers, enemies, items, per-action clearance and escapes), danger potential, `apply_shield` |
| `env/worker.cpp` | episodes as forked processes, fresh seeded session each; rewinds after misses with resume snapshots; optional shield |
| `env/play.cpp` | `th08_play`: one episode or route with a policy (or `--member` per stage, ensembles), shield options, replays, `--trace FRAME`, `--forecast-check`; at a miss it prints the nearest hazards and what the native collision test hit |
| `th08rl/train.py`, `ppo.py`, `pool.py`, `model.py` | trainer; `ppo.shield_mask` mirrors `apply_shield` in the update |
| `scripts/stage_eval.py`, `route_eval.py` | evaluations over seed ranges (each seed in its own directory) |
| `scripts/export_policy.py`, `export_bundle.py` | checkpoint -> worker policy at the current observation; a difficulty's members from `policies/members.toml` |
| `configs/`, `experiments/` | experiment configs; notes, `index.tsv`, verified replays |
| `retail_host/` | native host for the retail exe ([RETAIL_HOST.md](RETAIL_HOST.md)); `build/retail_host/th08replay` verifies replays |

## Commands

```sh
cmake -S . -B build/rel -DCMAKE_BUILD_TYPE=Release && cmake --build build/rel --parallel 8
.venv/bin/python -m th08rl.train configs/<config>.toml          # stop: scripts/stop_run.sh configs/<config>.toml
.venv/bin/python scripts/export_policy.py runs/<run>/checkpoints/it00100.pt run/x.bin
python3 scripts/stage_eval.py run/x.bin --stage 6 --difficulty 3 --seeds 20000-20059 --jobs 7 \
  --temperature 0.5 --shield 3 --anti-trap --shield-margin 2
.venv/bin/python scripts/export_bundle.py normal                  # prints the route_eval command
```

Stage indices: 0-2 Stages 1-3, 3 Stage 4A, 5 Stage 5, 6 Final A;
difficulty 0 Easy, 1 Normal, 2 Hard, 3 Lunatic. `th08_play` defaults to a
decision every 2 frames and 30,000 frames: pass `--decision-frames 1
--max-frames 50000` (the scripts do). Verify a replay on retail: copy it to
`replay/th8_01.rpy` in a scratch directory and run
`build/retail_host/th08replay <dir>`; in the port:
`build/th08-solver/th08_replay_check <th08.dat> <replay> <rows-out>`.

The venv needs torch from the CPU index with PyPI as fallback:
`pip install torch --index-url https://download.pytorch.org/whl/cpu --extra-index-url https://pypi.org/simple`.

Seeds used so far (keep new evaluations on fresh ranges): Easy/Normal
selection 1100-1219, held-out 1340-1459 and 1600-1659, complete routes up to
8079; Lunatic selection 20000-20999, held-out 21000-21999, routes 22000 on.

## Lessons

1. Survival reward alone teaches dodging but not shooting (E001); reward
   boss damage.
2. With misses in only ~15 of 61k decisions per batch, an entropy bonus of
   0.01 keeps the policy near uniform (E002); use 0.001.
3. Stop a run with `scripts/stop_run.sh`, check it with
   `scripts/run_alive.sh`: `pkill -f` / `pgrep -f` also match the calling
   shell.
4. Session creation writes `th08.cfg` and `score.dat` into the working
   directory; parallel processes need their own directories, or they read
   each other's half-written files and abort with a double free.
5. Dialogue advances only on fresh Shoot presses: `frame_input` taps Shoot
   during dialogue (E003).
6. Trace episodes (`th08_play --trace FRAME`) before tuning rewards, and look
   at the decisions before a miss, not only at the miss (E024, E025).
7. Decide every frame: focused speed is 2.3 px/frame and gaps are 2-3 px
   (E011 -> E012).
8. Evaluate at temperature 0.5: sampling at T 1 dies early, greedy repeats
   one mistake in seed-independent sections (V002, V003).
9. Sampled training logs overstate: choose checkpoints with `stage_eval` /
   `route_eval` on 60-120 seeds, never from the log (E039, E040, E047).
10. The per-action clearance (each action held 24 frames against moving
    hazards) was the largest gain of the policy itself; the contact penalty
    teaches the policy to use it.
11. Train later stages one network per stage from practice starts with long
    rewinds (30, resume points kept as snapshots); fine-tune with lr 1e-4.
12. Inputs that differ between practice and story runs (lives, bombs) hurt
    practice-trained members (observation 12); check with
    `TH08_DUMP_SCALARS=1 th08_play`.
13. Inputs act one frame late: the clearance's first frame moves by the
    previous action (observation 13; half of the shielded Final A clears).
14. The shield (owner-approved, general, screen-visible hazards):
    `apply_shield` in `env/obs.cpp`, `--shield K` in `th08_play` and the
    scripts, `[env] shield = K` in training (the PPO update masks the same
    actions). Choose its parameters on other seeds than the evaluation's
    and check them across stages and difficulties.
15. Being cornered: observation 14's escapes and `--anti-trap` (Normal 4A
    held out 70 -> 106/120).
16. Grazing kills through forecast errors: `--shield-margin 2` (Normal
    Final A held out 51 -> 77/120).
17. Verify replays on the retail executable and in the port; some desync on
    the native host as human replays do.
18. Find what killed the player: `th08_play` prints the native collision at
    a miss (bullet, lethal region or laser with its slot), and
    `TH08_TRACE_LASERS=1` prints every laser per frame with `--trace`.
19. A forecast cannot see a change that has not started: Lunatic card 134's
    lasers start rotating when they turn lethal. Forecast what is visible
    (observation 15), leave anticipation to training on the target
    difficulty (E058: Final A 0 -> 23/60).
20. Fine-tuning on a harder difficulty is not always better: E059 (Lunatic
    4A) fell below the Normal member it started from. Keep the old member
    in the comparison.

## Done

- Simulator, worker, trainer, evaluation and replay verification.
- Easy: 87.9% complete runs; Normal: 49.6%, with the shield.
- Lunatic: baseline per stage, observation 15, Final A and Stages 1-3
  members (E058, E061); the 4A member stays Normal's.
- Route members saved in `policies/` with `members.toml`.

## TODO

1. Lunatic: held-out check of E058 it100 and E061 it100 (seeds
   21000-21119; E061 final ties it100 on Stage 3 and is worth comparing);
   train Stage 5 (`configs/e060_lunatic_stage5.toml`, not run
   yet); continue Final A (E058 from it100) and 4A (a different start or
   longer training: E059 lost ground); then a complete Lunatic route
   evaluation (seeds 22000 on) and replays verified on retail.
2. Normal Final A (59%): analyse its misses with the collision report and
   train with the full shield in the loop (the Normal members were trained
   with the contact shield only).
3. Pure-RL numbers alongside the shielded ones for each new member, as the
   owner asked.
4. Hard and the other teams.
5. Play replays under Wine as well (so far: native retail host and port).
