# E013: the per-frame Stage 4A member, continued

Config: [configs/e013_easy_stage4a_frame2.toml](../../configs/e013_easy_stage4a_frame2.toml).
E012 continued from its final checkpoint. Stopped at iteration 205 (12.6M
decisions) for spell-card damage scaling (E014).

- Still no Stage 4A clear. Mean survival per 10 iterations 5,900-9,600
  frames (sampled), longest episodes 15,000-24,405 frames.
- Sampled play of iteration 56 (seeds 501-516): ten misses in the road
  (963-4,396 frames, 8-116 bullets), two in spell card 54, three in card 58,
  one in card 62 at 20,698 frames. The earliest road misses were single
  aimed bullets falling at ~3 px/frame.
- Greedy play of iteration 72 on the same seeds: mean 10,029 frames
  against 6,804 sampled (V002).
- Damage probe (th08_play --probe-damage 300, Stage 1 midboss, E008
  iteration 150): focused tracking under the boss takes 9.1-9.5 life per
  frame, focused standing 4.3-6.9, unfocused 4.2-6.0. In spell card 54 the
  member took 0.26 per frame: the game divides shot damage by 7 during
  spell cards (and by 9 after a boss phase starts). The damage reward was
  therefore near zero during cards, and the member outlasted them instead
  of breaking them; E014 scales card damage by 7 in the reward.
