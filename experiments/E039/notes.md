# E039: Stage 4A alone with long rewinds

Config: [configs/e039_easy_stage4a_rewinds.toml](../../configs/e039_easy_stage4a_rewinds.toml).
Stage 4A alone, 30 rewinds with resume points kept, observation version
11, contact penalty 0.1; warm start E030 iteration 75. Stopped at
iteration ~125 (7.7M decisions).

| Iterations | Fresh clears (T 1) | Mean frames | Rewound clears |
| --- | ---: | ---: | ---: |
| 1-20 | 20/48 | 17,995 | 25/39 |
| 21-40 | 18/46 | 17,613 | 27/45 |
| 41-60 | 31/55 | 19,408 | 25/41 |
| 61-80 | 26/50 | 17,303 | 23/38 |
| 81-100 | 20/50 | 17,972 | 29/39 |
| 101-120 | 20/52 | 15,938 | 36/51 |

Seeds 900-929, T 0.5: iteration 50 12/30, 75 19/30 (mean 19,709 frames),
100 13/30, 125 14/30; E030 iteration 75 under version 11: 11/30. Iteration
75 becomes the 4A member. Fresh clears fell after iteration 80 while
rewound ones rose: with long chains most data comes from the later parts.
