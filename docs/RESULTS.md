# Results

Status of the Easy route for Scarlet Team (1, 2, 3, 4A, 5, Final A) on
November 30, 2026. Every number is a no-miss clear from the stage start
(Stage 1 as a story run, later stages in practice mode), played by learned
policies only: no search, no lookahead, no script state.

| Stage | Member | Clears from the stage start | Survival (mean / longest frames) | Human Easy clear |
| --- | --- | --- | --- | ---: |
| Stage 1 | E018 it128 (per-frame) | T 0.5 17/30; in complete runs 26/60 | ~11,200 / clears | 9,005 |
| Stage 2 | E018 it128 (per-frame) | T 0.5 11/30 from practice starts; in complete runs 4/26 | ~10,400 / clears | 11,902 |
| Stage 3 | E017 it125 (per-frame) | T 0.5 6/30, greedy 5/30 | ~7,900 / clears | 11,529 |
| Stage 4A | E013 it200 | none | ~10,000 greedy / 24,405 | 17,986 |
| Stage 5 | E015 it125 | none | ~8,400 at T 0.5 / ~21,800 | 17,989 |
| Final A | E016 it150 | none | 3,500-4,000 / ~9,200 | 27,743 |

**Latest (V019, December 1, 2026): 186 of 240 complete Easy runs (77.5%)**
clear without a miss or a bomb, with observation version 13 (the
clearance models the one-frame input delay) and the shield (`--shield 3`).
Per stage 100% / 99.6% / 99.6% / 98% (4A) / 99.6% (Stage 5) / 80% (Final
A). Replays verified on the retail `th08.exe` (`experiments/V019/replays/`).
Without the shield, on the same seeds (pure RL, V020): 29 of 240 (12.1%).

**Latest, shield 3 + anti-trap + 2 px margin (observation 14):** Easy 211 of
240 complete no-miss, no-bomb runs (87.9%, V028; Stages 1-5 all 240/240,
Final A 88%); Normal 119 of 240 (49.6%, V027; Final A 59%). Random replays
all identical on the retail th08.exe (`experiments/V027/replays/`,
`experiments/V028/replays/`).

**Easy with the anti-trap rule (V026):** 196 of 240 complete runs (81.7%);
Stages 1-5 all 240/240, Final A 82%.

**Normal with the anti-trap rule (V025):** 83 of 240 complete runs (34.6%)
with shield 3 + anti-trap (observation 14); per stage 100% / 100% / 98% /
89% (4A) / 94% (Stage 5) / 42% (Final A).

**Normal, V024 (4A member E056):** 36 of 240 (15.0%); 4A 61%, Final A 34%.
V023 and V024 together: 70 of 480 complete Normal runs (14.6%).

**Normal, Normal-trained members with the shield (V023):** 34 of 240
complete no-miss, no-bomb runs (14.2%); per stage 100% / 98% / 86% / 49%
(4A) / 87% (Stage 5) / 40% (Final A). Replays verified on the retail
`th08.exe` (`experiments/V023/replays/`).

**Normal, Easy-trained members (V021/V022):** with the shield 2 of 120
complete runs (verified on retail; Stage 2 94%, Stage 3 74%, 4A 17%);
without it none (Stage 1 80%, Stage 2 22%).

**With a shield (V017):** the same policies plus a hand-written safety rule
(`th08_play --shield 3`: rule out actions whose clearance predicts contact
within 3 frames when another action has none that soon) clear 57 of 240
complete runs (23.75%): Stage 1 100%, Stage 2 99%, Stage 3 97%, 4A 78%,
Stage 5 77%, Final A 41%. The shield is not part of the RL; the pure-RL
numbers are those of V014-V016.

**Pure RL (V016):** E048 for Stages 1-3 (91/120 chained clears of Stages
1-3 against 71/120 for E041): 8 of 240 complete runs (3.3%); V014-V016
together 24 of 720 (3.3%).

**V015** (4A played by a three-checkpoint ensemble, 4A 54/120 -> 71/120
from practice starts): 7 of 240 (2.9%); V014 and V015 together 16 of 480
complete runs (3.3%).

**V014:** 9 of 240 new complete Easy runs (3.75%) clear Final A
without a miss or a bomb; per stage 89% / 77% / 79% / 54% (4A) / 57%
(Stage 5) / 22.5% (Final A), members E041 / E039 / E042 / E044,
observation version 12. Seven of the nine replays play back identically on
the retail `th08.exe`; two desync in Stage 1 on the retail host, as 28 of
the 108 human replays do (`experiments/V014/replays/`).

V013: 3 of 180 (1.7%), all three verified on the retail `th08.exe`.

**First complete run (V011, December 1, 2026):** of 180 complete Easy runs
at T 0.5 with per-stage members E035 (Stages 1-3) / E039 (4A) / E032
(Stage 5) / E040 (Final A), one (seed 2116) cleared Final A without a miss
or a bomb; its replay plays back identically on the retail `th08.exe`
(`experiments/V011/replays/`). Per stage: Stage 1 88%, Stage 2 78%,
Stage 3 78%, 4A 41%, Stage 5 35%, Final A 1 of 14.

Complete runs (V010, 120 runs at T 0.5, per-stage members E035 / E030 /
E032 / E038): none; Stage 1 88%, Stage 2 80%, Stage 3 75%, 4A 40%, Stage 5
52%, Final A 0 of 13; 13 runs reached Final A. From its stage start Final
A's member clears 2 of 30. (V009, 60 runs with E033 for Final A: 6 reached
it.) (V008 with E026 for
Stages 1-3: 87%, 50%, 46%, 4A 2 of 12, one run reached Final A.) Practice-start members: 4A 11-13
of 30, Stage 5 14 of 30, Final A none (best mean ~9,500 of ~27,700 frames).

Previously (V007, 60 runs at T 0.5, E026 for Stages 1-3): none; 88%
clear Stage 1, 47% of those clear Stage 2, 76% of those clear Stage 3, so
19 of 60 runs reach Stage 4A, where the old members still fail (V006 with
E024: 55%, 24%, 1 of 8; V005 with practice-trained members: 43%, 15%, 1 of
4). The step came from the per-action clearance in the observation
(versions 9-10, E025-E026).

The gap between practice and complete runs is power: practice mode starts
Stage 2 at 112 of 128 power and Stage 3 at 128, while the policies leave
Stage 1 with ~30-40 (the human Easy replays: ~115) because they never
climb to the top of the screen, where the game collects all items. Training
on chained story runs (E019-E024) is the current direction.

The first cleared Stage 1 episode plays back identically in the headless
port and on the retail executable (`experiments/E006/replays/`).

## What moved the numbers

| Change | Effect | Experiment |
| --- | --- | --- |
| boss damage reward | the agent shoots the boss instead of outlasting it | E002 |
| tapping Shoot through dialogue | the Stage 1 boss arrives at ~5,500 frames instead of ~12,500 | E003-E004 |
| rewinds to a snapshot before each miss | hard sections replayed; boss damage doubled | E004 |
| potential-based danger shaping 1.0 | first Stage 1 clears | E005 |
| enemy motion in the observation | Stage 1 clears 0.4% -> 10% | E006 |
| per-stage members | first Stage 2 and Stage 3 clears | E007-E009 |
| side-wall shaping | the 4A member leaves the corners | E011 |
| a decision every frame | the 4A member passes card 54 (2-3 px gaps); Stage 3 member 0/12 -> 5-6/30 | E012, E017 |
| greedy or temperature 0.5 evaluation | 30-50% longer survival than sampled play | V002, V003 |

## What did not

| Change | Effect | Experiment |
| --- | --- | --- |
| survival reward only | dodges, never clears | E001 |
| entropy bonus 0.01 | near-uniform policy | E002 |
| one shared policy for all stages | Stages 3, 4A, 5, Final A plateau without clears | E007-E008 |
| behaviour cloning from 15 replays | 85% action accuracy, poor play | B001 |
| spell-card damage x7 in the reward | more damage, much less survival | E014 |
| power reward (5-40) and items in view | power at the Stage 1 clear stays ~30-40 | E019-E021 |
| auxiliary imitation of human replays (coef 0.1, 0.01) | play collapses (Stage 1 pass ~40% -> 0-2%) | E022, E023 |
| per-action clearance (each action held 24 frames, hazards moving linearly) | story runs: Stage 1 ~50% -> ~90%, Stage 2 ~20% -> ~65%, Stage 3 0 -> ~67% | E025, E026 |
| contact penalty (decision into predicted contact with a clear alternative) | later stages: 4A ~8k -> ~15k frames, first Stage 5 clears | E028, E029 |
| one stage per network for the later stages | 4A 0 -> 30-54%, Stage 5 5-20% -> 20-25% | E030, E031 |
| turning bullets in the clearance (version 11) | Stage 5 20-25% -> ~33% | E032 |
| 30 rewinds per episode, resume points kept as snapshots | Final A: chains reach and pass the last card; first clears from the stage start (2/30); 4A 11/30 -> 19/30; Stage 5 24/60 -> 29/60 | E037-E040, E039, E042 |
| lives and bombs fixed in the observation (version 12) | 4A in story runs 41% -> 51% (practice-trained members saw 8 lives / 3 bombs in training, 5-7 / 4-6 in story runs) | V012 |

Experiment records: [experiments/index.tsv](../experiments/index.tsv).
