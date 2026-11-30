# E022: auxiliary imitation, coefficient 0.1

Config: [configs/e022_easy_chain123_bc.toml](../../configs/e022_easy_chain123_bc.toml).
E021 plus the cross-entropy on 304,772 human samples (Stages 1-3 of the
eight Scarlet Team recordings) in every PPO minibatch, coefficient 0.1.
Stopped at iteration 21.

- The imitation term dominated: within 10 iterations the Stage 1 pass rate
  fell from ~40% to 2% (56 of 57 runs missed in Stage 1), entropy rose from
  1.0 to 1.66, demonstration cross-entropy 1.84. Cloned play alone is poor
  (B001), so pulling the policy towards it undoes the RL policy. E023 uses
  0.01.
