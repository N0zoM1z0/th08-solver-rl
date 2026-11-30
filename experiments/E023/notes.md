# E023: auxiliary imitation, coefficient 0.01

Config: [configs/e023_easy_chain123_bc001.toml](../../configs/e023_easy_chain123_bc001.toml).
E022 with the imitation coefficient 0.01. Stopped after ~15 iterations.

- Play collapsed as well: 0 of 50 runs passed Stage 1 in iterations 1-10,
  entropy 1.41, demonstration cross-entropy 2.84 (uniform over 18 actions:
  2.89). Even at 0.01 the imitation gradient outweighs PPO's (policy loss
  ~0.005), and the RL policy hardly predicts the human actions on human
  states, so the term rewrites the policy instead of nudging it.
- Not pursued further for now. Before another attempt: measure how far the
  human states are from the policy's own, and restrict demonstrations to
  the behaviour that is missing (item collection at the top) or anneal the
  coefficient from a much smaller value.
