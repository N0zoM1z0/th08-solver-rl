# E003: danger shaping, entropy 0.001, observation version 3

Config: [configs/e003_easy_stage1_shaped.toml](../../configs/e003_easy_stage1_shaped.toml).
From scratch with the boss/spell-time observation, potential-based danger
shaping (0.1) and entropy bonus 0.001. Stopped at iteration 94 (5.8M
decisions) when the dialogue stall below was found.

- Entropy fell from 2.89 to 2.40 by 3.7M decisions (E002 rose to 2.74): the
  policy now commits. Survival grew about as in E001 (mean 3,700-5,600
  frames, longest ~13,200).
- Traces of the E002 policy (th08_play, seed 11) showed why every run hit a
  wall at 13,000-16,000 frames: from frame ~5,900 to ~12,500 the pre-boss
  dialogue sat still. Dialogue waits advance only on a fresh Shoot press
  (`Gui.cpp`, at least 60 frames per line); with Shoot always held each line
  ran to its timeout. The boss fight proper began at ~12,500 frames, and the
  "wall" was the boss's first nonspell and spell card.
- Fix (protocol unchanged): `frame_input` releases Shoot on odd frames while
  dialogue is shown, as a player tapping Z. With it, the same policy meets
  the boss at ~5,500 frames.
