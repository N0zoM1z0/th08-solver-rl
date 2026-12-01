# E027: Stages 4A, 5 and Final A from practice, observation v10

Config: [configs/e027_easy_late_stages.toml](../../configs/e027_easy_late_stages.toml).
One network for Stage 4A, Stage 5 and Final A (practice starts), warm
start E026 iteration 200. Stopped at iteration 78 (4.8M decisions).

- No clears. Mean frames per 20 iterations: 4A 5,755 / 6,801 / 8,150;
  Stage 5 4,872 / 7,203 / 4,738; Final A 3,801 / 3,481 / 2,587.
- Final A at iteration 68 (12 seeds, T 0.5): 7 missed at frames 298-325,
  all high on the screen (y 61-200): the policy climbs to the top in the
  first 240 frames, then picks actions whose clearance predicts contact
  with p 0.9-1.0 while another action is clear (traced seed 6003). Stages
  1-3 trained it almost only at the bottom edge, and its use of the
  clearance did not carry over to other positions. E028 adds a penalty for
  such decisions.
