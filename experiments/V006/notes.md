# V006: complete Easy runs with the chained Stages 1-3 policy

As V005 (60 runs, seeds 2000-2059, T 0.5, per-frame), with E024 for
Stages 1-3 (or 1-2 with the E017 Stage 3 member) and E013 / E015 / E016 for
4A, 5 and Final A.

| Bundle | Pass Stage 1 | Pass Stage 2 | Pass Stage 3 | Complete |
| --- | ---: | ---: | ---: | ---: |
| V005: E018 (1-2) + E017 (3) | 26/60 (43%) | 4/26 (15%) | 1/4 | 0 |
| E024 final (1-3) | 33/60 (55%) | 8/33 (24%) | 0/8 | 0 |
| E024 iteration 160 (1-3) | 35/60 (58%) | 6/35 (17%) | 0/6 | 0 |
| E024 final (1-2) + E017 (3) | 33/60 (55%) | 8/33 (24%) | 1/8 | 0 |

Training on chained story runs raised Stages 1-2 in complete runs. Stage 3
is now the bottleneck: only runs that pass Stages 1-2 train it, too few.
JSON results: `route-*.json`.
