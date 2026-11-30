# E020: chained Stages 1-3 with items in the observation

Config: [configs/e020_easy_chain123_items.toml](../../configs/e020_easy_chain123_items.toml).
E019 with observation version 8 (the eight nearest items) and a power
reward of 10 per 128; warm start E019 iteration 75 (inputs expanded with
zero weights). Stopped at iteration ~62 (3.8M decisions).

- Per 10 iterations (sampled): Stage 1 passed 17-53%, Stage 2 0-25% of
  the runs that reached it, Stage 3 never cleared.
- Power at frame 6,000 of Stage 1 (iterations 25 and 58, T 0.5): 20-40 of
  128; the one Stage 1 clear left with 29. Items in view did not make the
  policy collect power yet. E021 raises the power reward to 40.
