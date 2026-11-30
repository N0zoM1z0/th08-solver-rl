# E016: Final A member deciding every frame

Config: [configs/e016_easy_final_a_frame.toml](../../configs/e016_easy_final_a_frame.toml).
Every episode starts Easy Final A in practice mode (max 50,000 frames; a
human Easy clear takes ~27,700); per-frame decisions; warm start E015
iteration 125. Stopped at iteration ~165 (10M decisions) on a plateau.

- No clear. Mean survival rose from ~1,900 to 3,500-4,000 frames by
  iteration 80 and stayed there; longest episodes 8,500-9,200 frames.
- Sampled play of iteration 37 (T 0.5, seeds 801-808): all eight misses in
  the road (1,500-4,600 frames) with 150-511 bullets on screen, the
  player at the bottom right (x 254-365).
