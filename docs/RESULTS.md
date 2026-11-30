# Results

Status of the Easy route for Scarlet Team (1, 2, 3, 4A, 5, Final A) on
November 30, 2026. Every number is a no-miss clear from the stage start
(Stage 1 as a story run, later stages in practice mode), played by learned
policies only: no search, no lookahead, no script state.

| Stage | Member | Clears from the stage start | Survival (mean / longest frames) | Human Easy clear |
| --- | --- | --- | --- | ---: |
| Stage 1 | E008 it150 | greedy 5/12, T 0.5 in complete runs 26/60 | ~9,900 / clears | 9,005 |
| Stage 2 | E008 it150 | greedy 3/12, in complete runs 5/26 | ~10,100 / clears | 11,902 |
| Stage 3 | E009 it300 | 1-8% sampled | 6,000-8,000 / clears | 11,529 |
| Stage 4A | E013 it200 | none | ~10,000 greedy / 24,405 | 17,986 |
| Stage 5 | E015 it125 | none | ~8,400 at T 0.5 / ~21,800 | 17,989 |
| Final A | E016 it150 | none | 3,500-4,000 / ~9,200 | 27,743 |

Complete runs (V004, 60 runs at T 0.5): none; 43% clear Stage 1, 19% of
those clear Stage 2, none clears Stage 3.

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
| a decision every frame | the 4A member passes card 54 (2-3 px gaps) | E012 |
| greedy or temperature 0.5 evaluation | 30-50% longer survival than sampled play | V002, V003 |

## What did not

| Change | Effect | Experiment |
| --- | --- | --- |
| survival reward only | dodges, never clears | E001 |
| entropy bonus 0.01 | near-uniform policy | E002 |
| one shared policy for all stages | Stages 3, 4A, 5, Final A plateau without clears | E007-E008 |
| behaviour cloning from 15 replays | 85% action accuracy, poor play | B001 |
| spell-card damage x7 in the reward | more damage, much less survival | E014 |

Experiment records: [experiments/index.tsv](../experiments/index.tsv).
