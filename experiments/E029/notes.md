# E029: later stages, contact penalty with a 16-frame alternative

Config: [configs/e029_easy_late_contact16.toml](../../configs/e029_easy_late_contact16.toml).
E028 with the contact penalty's alternative only needing to stay clear for
16 frames; warm start E028 iteration 75. Stopped at iteration 151 (9.3M
decisions) for E030.

Per 20 iterations (sampled, practice starts): clears / episodes (mean frames).

| Iterations | Stage 4A | Stage 5 | Final A | Penalty fired |
| --- | ---: | ---: | ---: | ---: |
| 1-20 | 0/17 (15,347) | 1/28 (10,936) | 0/21 (4,938) | 0.73% |
| 21-40 | 0/30 (13,948) | 1/18 (12,643) | 0/23 (5,003) | 0.71% |
| 41-60 | 0/25 (14,676) | 2/16 (11,989) | 0/35 (4,603) | 0.64% |
| 61-80 | 0/22 (15,294) | 2/19 (15,027) | 0/27 (5,301) | 0.64% |
| 81-100 | 0/21 (14,009) | 5/23 (14,024) | 0/15 (5,889) | 0.56% |
| 101-120 | 0/23 (14,758) | 2/20 (15,009) | 0/19 (6,353) | 0.56% |
| 121-140 | 0/22 (14,083) | 1/27 (12,854) | 0/22 (6,114) | 0.54% |

- First clears of Stage 5 (5-20% per block); 4A at ~14,000-15,000 of
  ~18,000 frames with no clear; Final A slowly from ~4,900 to ~6,300.
- 4A at iteration 62 (12 seeds, T 0.5): all misses in the boss fight
  (spells 58 and 62 and the nonspells between), 4 of 12 by enemy bodies.
  In the traced one (seed 4011) the clearance predicted the contact, a
  clear action existed one frame before, and the policy chose a contact
  action with p 1.00.
