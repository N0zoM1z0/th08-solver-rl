# E019: Stages 1-3 as one story run

Config: [configs/e019_easy_chain123.toml](../../configs/e019_easy_chain123.toml).
Episodes start a story run at Stage 1 and end at the Stage 3 clear (or a
miss); rewards include +5 per 128 power gained; per-frame decisions; warm
start E018 iteration 125. Stopped at iteration 83 (5.1M decisions).

- Per 10 iterations (sampled): Stage 1 passed 24-50%, Stage 2 0-20% of
  the runs that reached it, Stage 3 never cleared.
- Power at the Stage 1 clear (iteration 43, six runs at T 0.5): 34-38 of
  128, unchanged by the power reward. The human Easy Scarlet replays enter
  Stage 2 with 115-116 power and every later stage with 128. Items were not
  in the observation at all, so the power reward had nothing to act on.
  E020 adds the nearest items (observation version 8).
