# E024: chained Stages 1-3, long run

Config: [configs/e024_easy_chain123_long.toml](../../configs/e024_easy_chain123_long.toml).
E021's setting (story runs from Stage 1 to the Stage 3 clear, items in view,
power reward 40, per-frame decisions) continued from E021 iteration 75 for
25M decisions (407 iterations).

- Per 20 iterations (sampled): Stage 1 passed 37-64%, Stage 2 0-40% of the
  runs that reached it (mostly 15-25%), Stage 3 never cleared; entropy
  0.67-0.84 in the second half.
- Power at the Stage 1 clear (iteration 164, T 0.5): 29-46 of 128, as
  before; the policy learned to pass Stage 2 with low power rather than to
  collect more.
- Complete runs: see V006.
