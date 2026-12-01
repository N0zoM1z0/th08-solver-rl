# E042: Stage 5 alone with long rewinds

Config: [configs/e042_easy_stage5_rewinds.toml](../../configs/e042_easy_stage5_rewinds.toml).
Stage 5 alone, 30 rewinds with resume points kept, observation version 12;
warm start E032 iteration 100. Stopped at iteration 122 (7.5M decisions).

| Iterations | Fresh clears (T 1) | Mean frames | Rewound clears |
| --- | ---: | ---: | ---: |
| 1-20 | 30/58 | 17,254 | 20/34 |
| 21-40 | 25/55 | 16,959 | 31/50 |
| 41-60 | 32/57 | 18,219 | 28/35 |
| 61-80 | 27/60 | 17,131 | 32/61 |
| 81-100 | 27/60 | 15,579 | 34/54 |
| 101-120 | 26/60 | 16,501 | 34/48 |

Seeds 900-959, T 0.5: iteration 50 29/60 (mean 17,766), 75 28/60, 100
27/60; E032 iteration 100 24/60. Iteration 50 is the Stage 5 member of V013.
