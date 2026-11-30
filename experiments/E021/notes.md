# E021: chained Stages 1-3, power reward 40

Config: [configs/e021_easy_chain123_power40.toml](../../configs/e021_easy_chain123_power40.toml).
E020 with the power reward raised from 10 to 40 per 128; warm start E020
iteration 50. Stopped at iteration 76 (4.7M decisions).

- Per 10 iterations (sampled): Stage 1 passed 23-50%, Stage 2 0-11%,
  Stage 3 never cleared.
- Power at frame 6,000 (iteration 35, T 0.5): 29-41 of 128 (E020: 20-40);
  the two Stage 1 clears left with 38 and 41.
- The human Easy replay climbs to the top of the screen early in Stage 1
  (y 66-92 around frames 500-1,000 and 4,000), where the game collects all
  items, and has ~100 power by frame 4,000. The policy stays at the bottom
  edge (y 432) and never explored that. E022 adds an auxiliary imitation
  loss on the human replays.
