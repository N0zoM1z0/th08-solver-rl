# E004: Shoot tapped through dialogue, rewinds after misses

Config: [configs/e004_easy_stage1_rewind.toml](../../configs/e004_easy_stage1_rewind.toml).
E003 plus `frame_input` (Shoot released on odd frames during dialogue) and
rewinds: each stage-start episode keeps three snapshots, 240 frames apart,
and after a miss continues from the oldest, up to three times. Warm start
from E003's iteration 75. Ended at iteration 101 (6.2M decisions): a first
stop attempt at iteration 84 missed the trainer (see
`scripts/stop_run.sh`), so it ran on next to E005 for about 17 iterations.
The machine was heavily loaded (PPO updates of 5-16 s at times).

- Boss damage rose to 6,000-9,600 life per 1,000 frames (E002: 3,000-4,400),
  as the boss now arrives at ~5,500 frames and rewound episodes start near
  it. Each iteration held 10-20 stage-start episodes and 35-47 rewound ones.
- No stage-start episode cleared. Mean survival 3,200-5,700 frames,
  longest 6,700-11,000; entropy fell from 2.38 to 1.82.
- Greedy play of iteration 61 (th08_play, seeds 1-10) died at 1,926-5,012
  frames with only 7-14 bullets on screen: the greedy action pins the
  player against a wall or into the bottom-right corner, where it stays
  motionless until an aimed shot arrives. With entropy around 2.1 (about 8
  equally likely actions) the sampled policy is still largely a random
  walk, and its argmax is degenerate.
- Danger shaping at 0.1 is weak: the mean danger per decision is ~0.01.
  Next (E005): shaping weight 1.0.
