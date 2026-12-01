# Observation v14 (escapes) and the anti-trap rule

Version 14 appends, per action a, its escapes: the fraction of follow-up
actions b that, taken after OBS_ESCAPE_SWITCH = 4 decisions of a (fixed in
advance, not tuned), stay clear of every forecast hazard for the rest of the
24-frame horizon (the first frame still moves by the previous action).
Computed only when some held action meets a hazard within the horizon; per
frame only the movers the player can reach by then are tested. Cost: ~7%
more time per frame (th08_play, Normal Final A, 12,000 frames: 8.43 s ->
9.02 s).

`--anti-trap` (with `--shield K`; `[env] anti_trap = true` in training, and
`ppo.shield_mask` alike) rules out, among the actions the shield leaves,
those with no escape when another one has some. Worker and Python masks
agree (24,576 Normal Final A decisions, 4,085 masked: 16.6%; no masked
action chosen; log-probabilities within 1.6e-5).

Motivation: on Normal 4A the shielded misses came with every action already
predicted to touch a bullet within 1-5 frames (E056 notes).

Held-out seeds 1220-1339 (not used for anything before), T 0.5, shield 3,
practice starts, version 14 (members expanded with zero weights):

| Stage | Member | Shield | Shield + anti-trap |
| --- | --- | ---: | ---: |
| Normal 4A | E056 it75 | 70/120 | 106/120 |
| Normal Final A | E055 it75 | 50/120 | 62/120 |
| Easy Final A | E050 it75 | 103/120 | 97/120 |

Complete runs: see below.
