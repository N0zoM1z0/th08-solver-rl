# Results

Scarlet Team on the route Stage 1, 2, 3, 4A, 5, Final A, December 1, 2026.
A complete run starts a story run at Stage 1 and clears Final A without a
miss or a bomb. "From the stage start" means a story run for Stage 1 and
practice mode for later stages. Every number comes from learned policies
plus, where stated, the shield (a hand-written rule on the policy's
logits); nothing searches game futures or reads script state. All play is
sampled at temperature 0.5 with a decision every frame; seeds of reported
evaluations were never used for training or for choosing parameters.

## Current

| Difficulty | Complete runs | Stage 1 | Stage 2 | Stage 3 | 4A | Stage 5 | Final A | Record |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Easy | **211/240 (87.9%)** | 100% | 100% | 100% | 100% | 100% | 88% | V028 |
| Normal | **119/240 (49.6%)** | 100% | 99.6% | 98% | 90% | 95% | 59% | V027 |
| Lunatic | no route evaluation yet | 98%* | 98%* | 83%* | 73%* | 93%* | 38%* | L001 |

Easy and Normal: shield 3 + anti-trap + 2 px margin, observation 14,
per-stage rates of the runs reaching each stage. *Lunatic: clears from the
stage start on 60 selection seeds (20000-20059) with the members chosen
on those same seeds, so they overstate a little; held-out and route
evaluations are still to be done. Members: [policies/members.toml](../policies/members.toml).

Without the shield (the policy alone, observation 13) Easy completes 29 of
240 runs (12.1%, V020). Random replays of complete runs play back
identically on the retail `th08.exe` (native host) and in the port's
replay checker: `experiments/V011`, `V013`-`V015`, `V017`, `V019`,
`V021`, `V023`, `V025`-`V028` (`replays/`). About a quarter of agent
replays desync on the native host, mostly in Stage 1, as 28 of 108 human
replays do; no replay that played back differed in outcome.

## Lunatic (L001)

Normal members played Lunatic from the stage starts: 59/60, 59/60, 39/60,
44/60, 56/60 and 0/60 for Final A (mean 14,133 frames). 24 of 30 Final A
runs ended in card 134, whose lasers show a fixed warning line for 60
frames and start rotating (0.0073 rad/frame) the moment they turn lethal.
Observation 15 forecasts rotating and moving lasers (as observation 11
does for turning bullets); it changed no Easy or Normal episode on the
regression seeds but cannot see a rotation before it starts, so avoiding
such warning lines is left to training.

| Member | Trained from | Lunatic clears from the stage start (seeds 20000-20059) |
| --- | --- | --- |
| E058 it100 (Final A) | E055 it75 (Normal) | 23/60 (Normal member: 0/60) |
| E061 it100 (Stages 1-3) | E053 it75 (Normal) | Stage 3 50/60 (Normal member: 39/60); Stages 1 and 2 59/60 each, unchanged |
| E059 (4A) | E056 it75 (Normal) | best 36/60, worse than the Normal member's 44/60: not used |

## History of complete runs

| Record | Setup | Complete runs |
| --- | --- | --- |
| V011 | Easy, first complete run (seed 2116), pure RL | 1/180 |
| V014-V016 | Easy, per-stage members, observation 12, pure RL | 24/720 (3.3%) |
| V017 | Easy, + shield 3 | 57/240 (23.75%) |
| V018 | Easy, new Stage 5 member, pure RL | 10/240 (4.2%) |
| V019 | Easy, observation 13 (input delay), shield 3 | 186/240 (77.5%) |
| V020 | V019 without the shield | 29/240 (12.1%) |
| V021 / V022 | Normal with the Easy members, shield 3 / none | 2/120 / 0/120 |
| V023 / V024 | Normal members, shield 3 | 34/240 / 36/240 |
| V025 / V026 | Normal / Easy, observation 14, + anti-trap | 83/240 (34.6%) / 196/240 (81.7%) |
| V027 / V028 | Normal / Easy, + 2 px margin | 119/240 (49.6%) / 211/240 (87.9%) |

Before V011 no run cleared Final A: V004-V010 reached 4A, Stage 5 and
finally Final A as the clearance, per-stage members and long rewinds came
in (V007: 19 of 60 runs reached 4A; V010: 13 of 120 reached Final A).

## What moved the numbers

| Change | Effect | Experiment |
| --- | --- | --- |
| boss damage reward | the agent shoots the boss instead of outlasting it | E002 |
| tapping Shoot through dialogue | the Stage 1 boss arrives at ~5,500 frames instead of ~12,500 | E003-E004 |
| rewinds to a snapshot before each miss | hard sections replayed; boss damage doubled | E004 |
| potential-based danger shaping 1.0 | first Stage 1 clears | E005 |
| enemy motion in the observation | Stage 1 clears 0.4% -> 10% | E006 |
| per-stage members | first Stage 2 and Stage 3 clears; later 4A 0 -> 30-54% | E007-E009, E030 |
| side-wall shaping | the 4A member leaves the corners | E011 |
| a decision every frame | passes 2-3 px gaps (focused speed 2.3 px/frame) | E012, E017 |
| temperature 0.5 evaluation | 30-50% longer survival than sampled play; greedy repeats mistakes | V002, V003 |
| per-action clearance (each action held 24 frames against moving hazards, observation 9-10) | story runs: Stage 1 ~50% -> ~90%, Stage 2 ~20% -> ~65%, Stage 3 0 -> ~67% | E025, E026 |
| contact penalty in the reward | 4A ~8k -> ~15k frames, first Stage 5 clears | E028, E029 |
| turning bullets in the clearance (observation 11) | Stage 5 20-25% -> ~33% | E032 |
| 30 rewinds per episode, resume points kept as snapshots | first Final A clears from the stage start | E037-E040 |
| lives and bombs fixed in the observation (observation 12) | 4A in story runs 41% -> 51% | V012 |
| learning rate 1e-4 for fine-tuning | later checkpoints stop collapsing | E044, E048, E049 |
| the shield (`--shield 3`) | Easy complete runs 3.3% -> 23.75% | V017 |
| one-frame input delay in the clearance (observation 13) | Easy 23.75% -> 77.5% with the shield; pure RL 4.2% -> 12.1% | V019, V020 |
| per-action escapes + anti-trap (observation 14) | Normal 15% -> 34.6%; Easy 77.5% -> 81.7% | V025, V026 |
| 2 px shield margin | Normal 34.6% -> 49.6%; Easy 81.7% -> 87.9% | V027, V028 |
| training on the target difficulty | Normal members: Normal 1.7% -> 14.2%; Lunatic Final A 0 -> 23/60, Stage 3 39 -> 50/60 | V023, E058, E061 |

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
| long rewinds for the chained Stages 1-3 | worse than 3 rewinds | E043 |
| a wider network (hidden 512) | no gain | E047 |
| continuing Normal Final A training | no gain | E057 |
| a three-checkpoint ensemble for Normal 4A | 48/120 vs 62/120 for the best single member | E052 |
| forecasting lasers from a single frame's change | no change on Lunatic Final A | L001 |
| training 4A on Lunatic | worse than the Normal member (36/60 vs 44/60) | E059 |

Experiment records: [experiments/index.tsv](../experiments/index.tsv).
