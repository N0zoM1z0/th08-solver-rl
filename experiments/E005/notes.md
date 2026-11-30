# E005: danger shaping 1.0

Config: [configs/e005_easy_stage1_shaping1.toml](../../configs/e005_easy_stage1_shaping1.toml).
E004 with the danger shaping weight raised from 0.1 to 1.0, warm start from
E004's iteration 75. Stopped at iteration 214 (13.1M decisions) to add
enemy motion to the observation.

| Iterations | Decisions | Mean frames (stage-start episodes) | Longest | Clears |
| --- | ---: | ---: | ---: | ---: |
| 1-25 | 1.5M | 4,372 | 13,346 | 0 |
| 51-75 | 4.6M | 4,671 | 11,260 | 0 |
| 101-125 | 7.7M | 4,478 | 13,639 | 0 |
| 126-150 | 9.2M | 4,560 | 13,989 | 2 |
| 151-175 | 10.8M | 5,175 | 13,989 | 1 |
| 176-200 | 12.3M | 4,893 | 13,575 | 1 |

- **First Stage 1 clears from the stage start** (iteration 129 onwards): 4
  of roughly 1,000 stage-start episodes in iterations 126-200 (0.4%).
- Mean survival stayed at 4,400-5,200 frames; entropy fell to 1.53.
- Sampled play of iteration 81 (th08_play --sample, seeds 21-28): five of
  eight episodes died at 2,330-2,640 frames near the top of the right wall
  (y 85-205), rammed by an enemy (body gap 0) among 10-21 enemies; the other
  deaths came in the boss's first nonspell at 6,600-6,900 frames. Enemy
  bodies in the observation had no velocity, and the 6 px danger kernel
  only reacts a frame or two before contact.
- Next (E006): observation version 6 (nearest enemies with motion), 12 px
  danger kernel, warm start from iteration 200.
