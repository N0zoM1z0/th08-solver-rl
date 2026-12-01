# V014 replays

Nine complete Easy runs (Scarlet Team, story mode from Stage 1, no miss,
no bomb in the port), policies E041 final (Stages 1-3), E039 it75 (4A),
E042 it50 (Stage 5), E044 it75 (Final A), sampled at T 0.5, observation
version 12.

| File | Game seed | End score | Retail th08.exe (native host) | Port checker |
| --- | ---: | ---: | --- | --- |
| `easy-scarlet-complete-seed2195.rpy` | 2195 | 72,117,626 | same six stage-end scores, ending | natural to the end, 0 deaths, 0 bombs |
| `easy-scarlet-complete-seed2208.rpy` | 2208 | 71,799,010 | desyncs in Stage 1 (3 deaths at score 206,238) | natural to the end, 0 deaths, 0 bombs |
| `easy-scarlet-complete-seed2209.rpy` | 2209 | 71,823,950 | desyncs in Stage 1 (3 deaths at score 176,491) | natural to the end, 0 deaths, 0 bombs |
| `easy-scarlet-complete-seed2222.rpy` | 2222 | 71,100,394 | same six stage-end scores, ending | natural to the end, 0 deaths, 0 bombs |
| `easy-scarlet-complete-seed2238.rpy` | 2238 | 71,794,444 | same six stage-end scores, ending | natural to the end, 0 deaths, 0 bombs |
| `easy-scarlet-complete-seed2279.rpy` | 2279 | 70,508,114 | same six stage-end scores, ending | natural to the end, 0 deaths, 0 bombs |
| `easy-scarlet-complete-seed2315.rpy` | 2315 | 70,811,475 | same six stage-end scores, ending | natural to the end, 0 deaths, 0 bombs |
| `easy-scarlet-complete-seed2359.rpy` | 2359 | 71,505,386 | same six stage-end scores, ending | natural to the end, 0 deaths, 0 bombs |
| `easy-scarlet-complete-seed2381.rpy` | 2381 | 71,915,763 | same six stage-end scores, ending | natural to the end, 0 deaths, 0 bombs |

Seven play back on the retail executable exactly as in the port. Two
(seeds 2208, 2209) desync in Stage 1 on the retail host, reproducibly and
alone: the same failure as 28 of the 108 human corpus replays on that host
(docs/RETAIL_HOST.md), whose cause is not found. They play back naturally
in the port. Not yet played under Wine.
