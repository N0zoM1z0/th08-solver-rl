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
