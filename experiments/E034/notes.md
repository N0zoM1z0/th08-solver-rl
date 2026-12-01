# E034: Final A alone, contact penalty 0.5

Config: [configs/e034_easy_final_a_contact05.toml](../../configs/e034_easy_final_a_contact05.toml).
E033 with the contact penalty raised from 0.1 to 0.5; warm start E033
iteration 75. Stopped at iteration 121 (7.4M decisions).

- Sampled: no clears; mean frames 9,441 / 6,123 / 9,944 / 10,827 / 7,152 per
  20 iterations; the penalty fired on 0.64% -> 0.47% of decisions.
- At T 0.5 (iteration 84, 12 seeds) all 12 missed at frame ~450: during the
  first ~240 frames (player state 3, invulnerable at the stage start, so
  nothing there is ever penalised) the policy drifts to the top, and the
  opening wave of ~900 bullets from frame 300 catches it there. At T 1.0
  7 of 12 still did; the worker path (th08_play is not at fault) gave the
  same picture.
- Seeds 900-929: iteration 100 at T 0.5 mean 5,397 frames (20 of 30 under
  2,000), at T 1.0 11,881 (8 under 2,000); E033 iteration 75 at T 0.5
  9,473 (2 under 2,000), at T 1.0 9,399. No clears either way. E033
  iteration 75 stays the Final A member.
