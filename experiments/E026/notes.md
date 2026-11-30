# E026: chained Stages 1-3, lasers in the clearance, practice Stage 3

Config: [configs/e026_easy_chain123_lasers.toml](../../configs/e026_easy_chain123_lasers.toml).
E025 with observation version 10 (lasers in the per-action clearance) and a
third of the episodes starting Stage 3 in practice mode; warm start E025
iteration 150. Stopped at iteration 206 (12.7M decisions) for E027.

Per 20 iterations (sampled, story runs from Stage 1 / practice Stage 3):

| Iterations | Pass S1 | Pass S2 | Pass S3 | Stage 1-3 cleared | Practice S3 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1-20 | 83% | 40% | 0/8 | 0/24 | 5/10 |
| 21-40 | 96% | 68% | 4/15 | 4/23 | 3/12 |
| 61-80 | 78% | 48% | 5/10 | 5/27 | 6/13 |
| 101-120 | 88% | 48% | 5/10 | 5/24 | 13/16 |
| 141-160 | 92% | 65% | 10/15 | 10/25 | 8/15 |
| 161-180 | 96% | 68% | 10/15 | 10/23 | 9/16 |

Complete runs with iteration 200: V007.
