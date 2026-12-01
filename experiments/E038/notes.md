# E038: Final A alone, resume points kept

Config: [configs/e038_easy_final_a_resume.toml](../../configs/e038_easy_final_a_resume.toml).
E037 with the worker keeping each resume point as a snapshot; warm start
E037 iteration 150. Stopped at iteration 160 (9.8M decisions).

| Iterations | Fresh clears | Fresh mean frames | Rewound clears | Penalty fired |
| --- | ---: | ---: | ---: | ---: |
| 1-20 | 0/40 | 12,132 | 7/783 | 1.29% |
| 21-40 | 0/29 | 12,517 | 23/537 | 1.11% |
| 41-60 | 0/34 | 7,712 | 29/484 | 1.09% |
| 61-80 | 0/35 | 9,535 | 30/401 | 0.98% |
| 81-100 | 0/36 | 14,162 | 33/344 | 0.87% |
| 101-120 | 0/36 | 8,010 | 34/321 | 0.89% |
| 121-140 | 0/33 | 11,749 | 36/237 | 0.80% |

(Fresh episodes are sampled at T 1.)

- Iteration ~60, th08_play --rewinds 30 at T 0.5, seeds 6000-6011: all 12
  chains cleared Final A, seed 6009 without a miss; 42 of the 51 misses
  were in spell 143 (the last, a survival card), then 139 (3), 127 (2),
  119 (2), 135 (1), a nonspell (1).
- Seeds 900-929 from the stage start, T 0.5, no rewinds: iteration 100 0/30
  (mean 10,303), 125 2/30 (13,384), 150 2/30 (mean 15,068, median 14,230);
  E033 iteration 75 0/30 (9,473). The first Final A clears from its start.
