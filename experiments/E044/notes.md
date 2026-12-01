# E044: Final A, learning rate 1e-4

Config: [configs/e044_easy_final_a_lr1e4.toml](../../configs/e044_easy_final_a_lr1e4.toml).
E040 from iteration 75 with the learning rate lowered from 3e-4 to 1e-4.
Stopped at iteration 120 (7.4M decisions).

| Iterations | Fresh clears (T 1) | Fresh mean frames | Rewound clears |
| --- | ---: | ---: | ---: |
| 1-20 | 0/36 | 15,593 | 30/148 |
| 21-40 | 2/37 | 17,141 | 28/103 |
| 41-60 | 3/33 | 19,798 | 42/113 |
| 61-80 | 1/40 | 17,855 | 29/88 |
| 81-100 | 6/35 | 18,776 | 39/107 |

Seeds 900-959 from the stage start at T 0.5 (version 12): iteration 50
9/60, 75 12/60 (mean 19,898 frames), 100 10/60; E040 iteration 75 10/60
(5/60 with version 11 before). No collapse of later checkpoints this time;
iteration 75 is the Final A member of V014.
