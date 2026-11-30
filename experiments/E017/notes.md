# E017: Stage 3 member deciding every frame

Config: [configs/e017_easy_stage3_frame.toml](../../configs/e017_easy_stage3_frame.toml).
The 2-frame Stage 3 member (E009 iteration 300) retrained with a decision
every frame. Stopped at iteration 132 (8.1M decisions) on a plateau.

- Sampled clears in training: 5/37 in the first 10 iterations (E009:
  1-8%), then 9-24% per 10 iterations; 60 of 474 stage-start episodes
  (13%) over iterations 1-130. Mean survival 7,100-9,150 frames.
- `scripts/stage_eval.py`, iteration 125, seeds 900-929: T 0.5 6/30
  (mean 7,864 frames), greedy 5/30 (5,746), T 1.0 3/30 (7,350). E009 at
  iteration 300 cleared 0/12 greedy (V002).
