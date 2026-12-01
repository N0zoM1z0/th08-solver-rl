# L001: Lunatic baseline and observation version 15

Lunatic (difficulty 3), Scarlet Team. Seed ranges for Lunatic: selection
20000-20999, held-out 21000-21999, complete-route evaluations 22000 on.

## Baseline: the Normal members on Lunatic

Members of V027 (bundle6: E053 it75, E056 it75, E054 final, E055 it75),
observation 14, shield 3 + anti-trap + 2 px margin, T 0.5, seeds
20000-20059, stage starts (Stage 1 a story run, later stages practice):

| Stage | Clears |
| --- | --- |
| Stage 1 | 59/60 |
| Stage 2 | 59/60 |
| Stage 3 | 39/60 |
| Stage 4A | 44/60 |
| Stage 5 | 56/60 |
| Final A | 0/60 (mean 14,133 frames) |

## Where Final A ends

Seeds 20000-20029, one decision per frame (th08_play defaults to two; the
first look used two and is discarded), binned by the card at the miss and
by what the native collision test hit (`th08_play` now prints it):

| | Card 126 | Card 130 | Card 134 | Mean frames |
| --- | --- | --- | --- | --- |
| observation 14 | 2 | 7 | 21 | 14,405 |
| observation 15 | 2 bullet | 7 bullet | 3 bullet, 18 laser | 14,939 |

Card 134's lasers show a warning line at a fixed angle for 60 frames, then
become lethal and start rotating at 0.0073 rad/frame (about 1.3 px/frame at
170 px from the origin). The clearance treated beams as fixed, so it saw a
2.6 px gap until the beam touched the player (seed 20010: laser slot 3,
0.1 px overlap, three frames after it turned lethal).

Observation 15 forecasts each laser's rotation and origin motion when they
changed the same way over the last two frames (as version 11 does for
turning bullets). Carrying a single frame's change instead made no
difference (14,942 mean frames, same misses): by the time the rotation is
seen the player is already in the beam's path. Avoiding warning lines that
will rotate is left to the policy (the observation has each laser's angle,
whether it is lethal and the frames until it is).

Regression check, seeds 1600-1659, v14 vs v15 binaries with the same
policies: Normal Final A 35/60 vs 35/60, Easy Final A 56/60 vs 56/60,
Normal 4A 56/60 vs 56/60, Normal Stage 5 57/60 vs 57/60, with identical
mean frames (no episode changed).

## E058: Lunatic Final A

Config [e058_lunatic_final_a.toml](../../configs/e058_lunatic_final_a.toml):
E055 it75 (Normal Final A) on Lunatic Final A practice, observation 15, the
full shield in training (contact 3, anti-trap, 2 px margin), 30 rewinds,
lr 1e-4, 8 workers x 7,680 steps, 10M steps (163 iterations, ~25 min).
Stage-start episodes grew from ~15,700 to ~31,000 frames in the log.

Selection seeds 20000-20059, T 0.5, full shield:

| Checkpoint | it50 | it100 | it125 | it150 | final |
| --- | --- | --- | --- | --- | --- |
| Clears | 2/60 | 23/60 | 16/60 | 18/60 | 16/60 |
| Mean frames | 16,753 | 23,224 | 25,030 | 25,820 | 26,332 |

Baseline (E055 it75): 0/60, 14,133 mean frames.

## E059: Lunatic 4A

Config [e059_lunatic_stage4a.toml](../../configs/e059_lunatic_stage4a.toml):
E056 it75 (Normal 4A) on Lunatic 4A practice, same setup as E058, 10M
steps (163 iterations, ~28 min).

| Checkpoint | it50 | it100 | it150 | final |
| --- | --- | --- | --- | --- |
| Clears | 36/60 | 36/60 | 29/60 | 34/60 |
| Mean frames | 24,795 | 25,264 | 22,815 | 25,004 |

Baseline (E056 it75): 44/60, 25,299 mean frames. Every checkpoint is
worse than the Normal member it started from, so the Lunatic route keeps
E056 it75 for 4A.

## E061: Lunatic Stages 1-3

Config [e061_lunatic_chain123.toml](../../configs/e061_lunatic_chain123.toml):
E053 it75 (Normal Stages 1-3) on Lunatic, two thirds story runs from
Stage 1 (three stages chained, 80,000 frames) and one third practice
Stage 3, 3 rewinds, otherwise as E058; 10M steps (163 iterations, ~31 min).

Stage 3 from the stage start, seeds 20000-20059:

| Checkpoint | it50 | it100 | it150 | final |
| --- | --- | --- | --- | --- |
| Clears | 50/60 | 50/60 | 50/60 | 51/60 |
| Mean frames | 17,074 | 16,725 | 16,988 | 17,326 |

Baseline (E053 it75): 39/60, 14,868 mean frames. it100 on Stages 1 and 2
(story run and practice): 59/60 and 59/60, as the Normal member. it100 is
the Lunatic member for Stages 1-3 (`policies/lunatic/E061-it100.pt`);
final is level with it on Stage 3 but was not checked on Stages 1-2.

## Members

[policies/members.toml](../../policies/members.toml), table `lunatic`:
E061 it100 (Stages 1-3), E056 it75 (4A, Normal), E054 final (Stage 5,
Normal), E058 it100 (Final A). Clears from the stage start on the
selection seeds: 59, 59, 50, 44, 56, 23 of 60. Chosen on those seeds, so
the numbers overstate a little; a held-out check (21000-21999) and a
complete route evaluation (22000 on) are still to be done.
