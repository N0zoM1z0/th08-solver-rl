# E014: spell-card damage scaled by 7 in the reward

Config: [configs/e014_easy_stage4a_spelldmg.toml](../../configs/e014_easy_stage4a_spelldmg.toml).
The per-frame Stage 4A member (warm start E013 iteration 200) with boss
damage during spell cards multiplied by 7, undoing the game's division.
Stopped at iteration 83 (5.1M decisions).

| Iterations | Stage 4A clears | Mean frames | Longest | Damage per 1,000 frames |
| --- | ---: | ---: | ---: | ---: |
| 1-10 | 0/35 | 7,865 | 19,405 | 8,202 |
| 21-30 | 0/37 | 7,127 | 15,646 | 9,379 |
| 31-40 | 0/35 | 8,472 | 18,689 | 9,643 |
| 51-60 | 0/37 | 5,846 | 15,100 | 10,550 |
| 61-70 | 0/35 | 5,511 | 13,349 | 8,759 |

- The reward did make the member attack harder (damage rate up ~30%; the
  logged rate includes the x7 card damage), but survival fell from
  ~7,900 to ~5,500 frames and the longest episodes from ~20,000 to
  ~13,000: it traded survival for damage. Not used further.
