# E002: Easy Stage 1, boss damage reward, warm start from E001

Config: [configs/e002_easy_stage1_damage.toml](../../configs/e002_easy_stage1_damage.toml).
As E001 with +0.0005 per point of boss life taken and -10 at the miss,
starting from E001's iteration 150. Stopped by hand at iteration 128 (7.9M
decisions): no clears.

- Boss damage stayed at 3,000-4,400 life per 1,000 frames; the human Easy
  clear deals about 9,000.
- The policy stayed nearly uniform: entropy rose from 2.67 to 2.74 (the
  maximum for 18 actions is 2.89) while approx_kl was about 0.005 per
  iteration. Each 61,440-decision batch held only 11-19 misses, so almost
  every advantage was noise and the entropy bonus (0.01) won.
- V001 (iteration 125, 30 episodes, seeds from 1000): sampled 0/30 clears,
  mean 8,174 frames; greedy 0/30, mean 8,710 frames. Misses cluster at
  2,000-5,400 frames (the midboss) and 13,000-15,900 frames (late boss
  cards); no episode survived past 15,900 frames.
- th08_play traces show the player pinned to the bottom edge (y = 432) and
  wandering sideways; it died to the midboss's nonspell with about 50
  bullets on screen.
- Next (E003): boss position, life and spell time in the observation,
  potential-based danger shaping (env/obs.hpp), entropy bonus 0.001, from
  scratch.
