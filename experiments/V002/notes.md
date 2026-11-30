# V002: greedy versus sampled play of the stage members

th08_play, 12 stage-start episodes each (seeds 601-612; Stage 4A: 16
episodes, seeds 501-516), November 30, 2026. Stage 1 starts a story run,
the others practice mode; members trained with 2-frame decisions are played
with 2-frame decisions.

| Stage | Policy | Sampled: clears, mean frames | Greedy: clears, mean frames |
| --- | --- | --- | --- |
| Stage 1 | E008 iteration 150 | 2/12, 8,968 | 5/12, 9,904 |
| Stage 2 | E008 iteration 150 | 0/12, 5,544 | 3/12, 10,130 |
| Stage 3 | E009 iteration 300 | 1/12, 6,319 | 0/12, 8,101 |
| Stage 4A | E013 iteration 72 (per-frame) | 0/16, 6,804 | 0/16, 10,029 |

Greedy play survives longer on every stage and clears more on Stages 1 and
2; the training logs (sampled play) understate the members. A complete
Easy run is still out of reach: Stage 4A, Stage 5 and Final A have no
clear yet.
