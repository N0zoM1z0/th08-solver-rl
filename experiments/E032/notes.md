# E032: Stage 5 alone, turning bullets in the clearance

Config: [configs/e032_easy_stage5_turning.toml](../../configs/e032_easy_stage5_turning.toml).
E031 with observation version 11 (bullets with a steady turn or speed
change over the last two frames keep it in the clearance's forecast), warm
start E031 iteration 100. Restarted once after the first minutes: the first
version carried on every one-frame change, which made Stage 4A's forecast
worse. Stopped at iteration 114 (7.0M decisions).

| Iterations | Clears (sampled) | Mean frames | Penalty fired |
| --- | ---: | ---: | ---: |
| 1-20 | 12/56 | 15,807 | 0.34% |
| 21-40 | 13/61 | 14,389 | 0.33% |
| 41-60 | 19/56 | 15,991 | 0.30% |
| 61-80 | 19/59 | 16,270 | 0.29% |
| 81-100 | 18/57 | 16,031 | 0.23% |

Checkpoints on seeds 900-929 (practice Stage 5, T 0.5): iteration 50
10/30, 75 7/30, 100 14/30 (mean 16,893 frames). E031 (straight-line
clearance) stayed at 20-25% sampled.

Forecast check (`th08_play --forecast-check`, one episode per stage, error
of bullet positions 8 frames ahead, straight line -> version 11): Stage 5
0.74 -> 0.31 px (bullets changing velocity 3.12 -> 0.57), Final A 0.68 ->
0.33 (3.32 -> 1.44), Stage 4A 0.30 -> 0.26 (2.85 -> 0.37), Stage 3 0.03 ->
0.01. The 4A member (E030 iteration 75, trained with version 10) under
version 11: 11/30 (13/30 before).
