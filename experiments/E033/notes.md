# E033: Final A alone

Config: [configs/e033_easy_final_a.toml](../../configs/e033_easy_final_a.toml).
Final A alone (practice), observation version 11, contact penalty 0.1 with
a 16-frame alternative; warm start E029 iteration 150. Stopped at
iteration ~78 (4.8M decisions).

- Sampled: no clears; mean frames 6,222 / 6,919 / 5,608 per 20 iterations.
- Iteration 70 at T 0.5 (12 seeds): 8 passed spell 119 (E028: 8 of 12
  missed in it) and all 8 missed in spell 131 (frames 14,968-15,578, boss
  life ~1,300-1,700 of 20,000), near the right wall (x 338-376). Traced
  (seed 6003): the last decisions chose actions predicted to touch a bullet
  in 4-6 frames with p 0.96-0.99 while a clear one existed (the penalty
  fired on them). E034 raises the penalty to 0.5.
