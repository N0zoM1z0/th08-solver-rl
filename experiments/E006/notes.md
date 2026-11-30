# E006: enemy motion in the observation, 12 px danger kernel

Config: [configs/e006_easy_stage1_enemies.toml](../../configs/e006_easy_stage1_enemies.toml).
E005 with observation version 6 (the eight nearest collidable enemies with
last-frame motion) and a 12 px danger kernel, warm start from E005's
iteration 200 (inputs expanded with zero weights). Stopped at iteration 204
(12.5M decisions) to train the whole Easy route (E007).

| Iterations | Decisions | Mean frames (stage-start episodes) | Clears | Entropy |
| --- | ---: | ---: | ---: | ---: |
| 1-25 | 1.5M | 5,899 | 2/254 | 1.55919 |
| 26-50 | 3.1M | 7,132 | 7/257 | 1.31243 |
| 51-75 | 4.6M | 7,096 | 0/258 | 1.3351 |
| 76-100 | 6.1M | 7,238 | 1/259 | 1.40695 |
| 101-125 | 7.7M | 7,829 | 15/229 | 1.34565 |
| 126-150 | 9.2M | 7,582 | 7/234 | 1.40313 |
| 151-175 | 10.8M | 7,795 | 19/233 | 1.38792 |
| 176-200 | 12.3M | 8,587 | 23/226 | 1.35736 |
| 201-204 | 12.5M | 7,960 | 2/37 | 1.34609 |

- Stage 1 clears from the stage start rose from 0.4% (E005) to about 10% in
  the last 25 iterations; mean survival from ~4,900 to ~8,600 frames.
  Explained variance of the critic stayed at 0.90-0.95.
- Sampled play of iteration 107 (seeds 31-42): 1 clear in 12; one enemy
  ram (E005: five in eight); the misses were bullets in the boss's spell
  cards 2 (around 9,000 frames) and 6 (12,400-13,300 frames), often with
  the card nearly broken (boss life 670-1,500 of 13,000).
- [replays/](replays/README.md): the first cleared episode as a replay. It
  plays back identically in the headless port and on the retail executable
  (retail host): end score 688,071, 13,628 gameplay frames, no miss.
