# V003: greedy, sampled and low-temperature play of the Stage 5 member

E015 iteration 113 (per-frame), Easy Stage 5 practice, seeds 701-712,
th08_play, November 30, 2026.

| Play | Mean frames | Notes |
| --- | ---: | --- |
| greedy | ~4,700 | 7 of 12 miss at frame 1,558-1,559: the early road does not depend on the seed, so the deterministic policy repeats one mistake |
| sampled, T = 1 | ~6,600 | deaths spread over road, nonspells and card 100 |
| sampled, T = 0.5 | 8,364 | longest 21,785 |
| sampled, T = 0.3 | 8,040 | longest 19,101 |

Greedy play is brittle where the game is seed-independent: one wrong
action recurs in every run. Low-temperature sampling keeps most of the
policy's decisiveness and avoids that; `th08_play --sample --temperature T`
and `scripts/route_eval.py --temperature T` evaluate this way. V002's
greedy advantage on Stages 1, 2 and 4A still holds; members should be
judged at T of about 0.5 and greedy.
