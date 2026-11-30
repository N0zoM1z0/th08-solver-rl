# E011: Stage 4A member with side-wall shaping

Config: [configs/e011_easy_stage4a_wall.toml](../../configs/e011_easy_stage4a_wall.toml).
E010 plus potential-based side-wall shaping (weight 1.0), warm start from
E010's iteration 125. Stopped at iteration ~55 (3.4M decisions) for
per-frame decisions (E012).

- Still no Stage 4A clear; mean survival 5,000-5,400 frames, longest
  8,300-8,600 frames (E010: never past ~8,300).
- Spell card 54 deaths (iteration 39, four seeds) no longer happen only in
  the corner: x = 159, 232, 291 and 376, always on the bottom edge
  (y 432), hit by slow (~1 px/frame), small (4x4) bullets falling from
  above among ~445 bullets, 5-9 px apart.
- Measured movement (Stage 4A practice): unfocused 3.6 px/frame, focused
  1.7-2.3 px/frame. A 2-frame focused decision moves ~4.6 px while the
  passable gaps are 2-3 px wide, so E012 decides every frame.
