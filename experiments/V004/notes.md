# V004: complete Easy runs with the stage-member bundle

`scripts/route_eval.py`, 60 story runs from Stage 1 (seeds 2000-2059),
Scarlet Team, Easy, sampling at temperature 0.5, a decision every frame,
November 30, 2026. Members: Stages 1-2 E008 iteration 150, Stage 3 E009
iteration 300 (both trained with 2-frame decisions), Stage 4A E013
iteration 200, Stage 5 E015 iteration 125, Final A E016 iteration 150.

| Furthest stage | Runs |
| --- | ---: |
| missed in Stage 1 | 34 |
| cleared Stage 1, missed in Stage 2 | 21 |
| cleared Stage 2, missed in Stage 3 | 5 |
| reached Stage 4A or later | 0 |

Stage pass rates within these runs: Stage 1 43% (26/60), Stage 2 19%
(5/26), Stage 3 0/5. No complete run. Results: [route-T05.json](route-T05.json).
