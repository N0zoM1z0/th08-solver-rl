# V005: complete Easy runs with the per-frame Stages 1-3 members

As V004 (60 runs, seeds 2000-2059, T 0.5, per-frame), with Stages 1-2 E018
iteration 128 and Stage 3 E017 iteration 125; 4A, 5 and Final A unchanged.

| Furthest stage | Runs |
| --- | ---: |
| missed in Stage 1 | 34 |
| missed in Stage 2 | 22 |
| missed in Stage 3 | 3 |
| missed in Stage 4A | 1 |

Stage 1 43% (26/60), Stage 2 15% (4/26), Stage 3 1/4, 4A 0/1. No
complete run. [route-T05.json](route-T05.json).

- A first attempt reported 3 runs as errors: parallel runs shared one
  working directory, where the game reads and writes th08.cfg and
  score.dat. Each run now has its own directory (route_eval.py,
  stage_eval.py).
- Stage 2 clears 37% from practice starts but 15% in complete runs: power
  at the Stage 1 clear was 29-43 of 128 (three runs), while practice mode
  starts Stage 2 at 112 (Stage 3: 86-103 against 128). The members trained
  on starts that complete runs never reach. E019 trains Stages 1-3 as one
  story run and rewards power gained.
