# E018: Stages 1-2 member deciding every frame

Config: [configs/e018_easy_stages12_frame.toml](../../configs/e018_easy_stages12_frame.toml).
Episodes start Stage 1 (story) or Stage 2 (practice mode); per-frame
decisions; warm start E017 iteration 125. Stopped at iteration 127 (7.8M).

- Sampled training clears over iterations 1-120: Stage 1 66/241 (27%),
  Stage 2 75/243 (31%).
- `scripts/stage_eval.py`, iteration 128, T 0.5, seeds 900-929: Stage 1
  17/30 (57%, mean 11,171 frames), Stage 2 11/30 (37%, 10,374). The
  2-frame member E008 cleared 5/12 and 3/12 greedy (V002).
