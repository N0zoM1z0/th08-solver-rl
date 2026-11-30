# E025: chained Stages 1-3 with per-action clearance

Config: [configs/e025_easy_chain123_clearance.toml](../../configs/e025_easy_chain123_clearance.toml).
E024's setting with observation version 9 (per action: the hitbox clearance
if held for 24 frames, bullets and collidable enemies moving linearly),
warm start E024 final. Stopped at iteration 168 (10.3M decisions) for E026.

Why: in V006 (E024), 14 of 27 Stage 1 misses came at the first boss
nonspell (frames 5,900-7,100) with 13-24 bullets on screen.
`th08_play --trace` showed the policy walking into a single slow bullet with
probability ~1.00 (4-5 of 13 while chasing an item that appeared on the
bullet) or standing still under one (p 0.85-0.90).

- Per 20 iterations (sampled): Stage 1 passed 43% at iteration 20, then
  69-86%; Stage 2 30-65% of the runs that reached it; Stage 3 cleared once
  (iteration 100, the first chained Stage 1-3 clear in training).
- The 14 seeds that missed in that nonspell with E024: 12 clear Stage 1
  with iteration 43.
- Diagnosis at iteration 69 (30 seeds, T 0.5): Stage 1 22/30, Stage 2 10/22;
  Stage 2 misses at its start (stage frames ~2,100-2,800: a lone slow bullet
  again, the clearance predicting contact while the policy kept moving, and
  one enemy ram) and in the boss's spell 17.
- Diagnosis at iteration 146, Stage 3 from practice (30 seeds): 3 clears;
  misses at stage frame ~1,300 (horizontal bullets along the bottom, player
  in the corner; 10), the boss card at ~8,500 (5) and the last card, spell 47
  (10), where lasers killed: the clearance did not include lasers.
- Inputs act one frame late (the position changes a frame after the action),
  so the clearance's first frame is one frame optimistic.
