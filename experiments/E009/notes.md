# E009: Stage 3 member

Config: [configs/e009_easy_stage3.toml](../../configs/e009_easy_stage3.toml).
Every episode starts Easy Stage 3 in practice mode; warm start from E008's
iteration 150. Stopped at iteration 321 (19.7M decisions) on a plateau; the
member for the bundle is the iteration 300 checkpoint.

Stage-start episodes per 40 iterations:

| Iterations | Decisions | Clears | Mean frames |
| --- | ---: | ---: | ---: |
| 1-40 | 2.5M | 0/484 | 3,877 |
| 41-80 | 4.9M | 0/415 | 5,167 |
| 81-120 | 7.4M | 0/405 | 4,430 |
| 121-160 | 9.8M | 0/369 | 5,163 |
| 161-200 | 12.3M | 1/343 | 5,713 |
| 201-240 | 14.7M | 15/328 | 6,433 |
| 241-280 | 17.2M | 8/310 | 6,196 |
| 281-320 | 19.7M | 13/332 | 5,837 |

- **First Stage 3 clears** from iteration ~200; 1-8% per 10 iterations from
  then on, mean survival 5,000-7,000 frames (E008: ~3,300, no clear).
- Sampled play of iteration 310 (seeds 101-120): 1 clear (19,715 frames)
  and 19 misses: 3 in the opening waves (2,000-2,500 frames), **8 in the
  midboss's nonspell** (3,700-4,600 frames, 117-214 bullets), 3 in the
  midboss's card 32, 3 in the boss's nonspell (9,200-9,600 frames) and 2 in
  its cards 39 and 43. The midboss nonspell is the main obstacle.
- Training stayed stable (approx_kl ~0.008, explained variance ~0.88); the
  fluctuations of the per-10-iteration rates come from only 80-100
  stage-start episodes each.
