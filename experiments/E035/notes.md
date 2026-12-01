# E035: chained Stages 1-3 with observation v11 and the contact penalty

Config: [configs/e035_easy_chain123_contact.toml](../../configs/e035_easy_chain123_contact.toml).
E026's setting with observation version 11 and the contact penalty (0.1,
alternative clear for 16 frames); warm start E026 iteration 200. Stopped at
iteration 155 (9.5M decisions).

Per 20 iterations (sampled, story runs / practice Stage 3):

| Iterations | Pass S1 | Pass S2 | Pass S3 | Stage 1-3 cleared | Practice S3 | Penalty fired |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1-20 | 18% | 11% | 0/1 | 0/51 | 1/28 | 0.30% |
| 21-40 | 83% | 53% | 6/8 | 6/18 | 11/17 | 0.20% |
| 41-60 | 91% | 63% | 13/19 | 13/33 | 4/9 | 0.18% |
| 61-80 | 86% | 58% | 9/14 | 9/28 | 2/4 | 0.17% |
| 81-100 | 96% | 58% | 7/14 | 7/25 | 6/12 | 0.17% |
| 101-120 | 90% | 69% | 14/18 | 14/29 | 6/6 | 0.13% |
| 121-140 | 96% | 68% | 9/15 | 9/23 | 12/20 | 0.14% |

The first block dipped (many misses and rewinds in iterations 2-20, and
short episodes end first) while the value function caught up with the new
reward term and the version 11 clearance; it recovered by iteration 21.
Complete runs with iteration 150: V009.
