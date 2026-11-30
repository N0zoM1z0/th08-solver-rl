# E012: Stage 4A member deciding every frame

Config: [configs/e012_easy_stage4a_frame.toml](../../configs/e012_easy_stage4a_frame.toml).
E011 with a decision every frame (gamma 0.9975 per decision, the same
horizon in frames), warm start from E011's iteration 50. Ran its full 25M
decisions (407 iterations); E013 continues from its final checkpoint.

Stage-start episodes per 50 iterations:

| Iterations | Decisions | Clears | Mean frames | Longest |
| --- | ---: | ---: | ---: | ---: |
| 1-50 | 3.1M | 0/336 | 5,485 | 9,489 |
| 51-100 | 6.1M | 0/315 | 5,649 | 12,049 |
| 101-150 | 9.2M | 0/242 | 5,853 | 16,837 |
| 151-200 | 12.3M | 0/212 | 6,653 | 17,334 |
| 201-250 | 15.4M | 0/208 | 6,443 | 17,676 |
| 251-300 | 18.4M | 0/207 | 6,712 | 19,204 |
| 301-350 | 21.5M | 0/211 | 6,972 | 19,540 |
| 351-400 | 24.6M | 0/183 | 7,836 | 20,801 |

- No Stage 4A clear yet, but the stage no longer ends at spell card 54:
  the longest episodes went from ~8,600 frames (E011) to 12,000 at
  iteration ~100 and ~20,800 at iteration 400, and mean survival from
  ~5,000 to 7,400-8,800 frames in the last 100 iterations. The human Easy
  Scarlet clears of Stage 4A take 17,986 and 18,313 frames; the agent
  needs longer because it damages the boss slowly (spell card 54: ~0.26
  life per frame).
- Sampled play of iteration 213 (seeds 401-408): four misses in the road
  (1,600-4,100 frames), two in the boss's nonspell (6,400-6,600), two in
  spell card 58 (12,300-13,400), the card after 54.
- Per-frame decisions halve the game time per iteration (episodes per 10
  iterations fell from ~150 to ~40) and cost ~1.5x the collection time.
