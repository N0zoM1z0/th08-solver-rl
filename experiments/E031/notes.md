# E031: Stage 5 alone with the contact penalty

Config: [configs/e031_easy_stage5_contact.toml](../../configs/e031_easy_stage5_contact.toml).
E030's setting on Stage 5 alone (practice), warm start E029 iteration 150.
Stopped at iteration 109 (6.7M decisions).

| Iterations | Clears (sampled) | Mean frames | Penalty fired |
| --- | ---: | ---: | ---: |
| 1-20 | 6/53 | 13,476 | 0.55% |
| 21-40 | 14/58 | 15,720 | 0.49% |
| 41-60 | 14/60 | 15,100 | 0.42% |
| 61-80 | 15/61 | 14,037 | 0.41% |
| 81-100 | 11/59 | 15,024 | 0.40% |

At iteration 89 (12 seeds, T 0.5): 2 clears; 5 of the 10 misses in spell
108 (boss life ~4,200-5,900 of 20,000, only 60-105 bullets), 2 in spell 104
(~370 bullets). Traced (seed 5011): spell 108's bullets curve (one went from
v (+0.53, +1.08) to (-1.20, -0.02)), and the straight-line clearance flipped
between clear and contact from frame to frame. E032 forecasts turning.
