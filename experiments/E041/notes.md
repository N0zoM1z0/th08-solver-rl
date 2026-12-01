# E041: chained Stages 1-3 fine-tuned with observation v12

Config: [configs/e041_easy_chain123_v12.toml](../../configs/e041_easy_chain123_v12.toml).
E035 with observation version 12 (lives and bombs fixed), warm start E035
iteration 150, 8M decisions (131 iterations, completed).

| Iterations | Pass S1 | Pass S2 | Pass S3 | Stage 1-3 cleared | Practice S3 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1-20 | 96% | 70% | 14/16 | 14/24 | 11/15 |
| 21-40 | 96% | 70% | 12/16 | 12/24 | 9/13 |
| 41-60 | 89% | 80% | 15/20 | 15/28 | 6/9 |
| 61-80 | 97% | 69% | 16/20 | 16/30 | 5/7 |
| 81-100 | 86% | 68% | 15/17 | 15/29 | 7/12 |
| 101-120 | 92% | 67% | 12/16 | 12/26 | 7/8 |

About half of the story runs clear Stages 1-3 (sampled at T 1), against up
to 48% for E035; no dip at the start this time.
