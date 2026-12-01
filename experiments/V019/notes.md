# V019: observation version 13 (input delay in the clearance) with the shield

Seeds 4580-4819 (new), T 0.5, shield 3: E048 final (Stages 1-3), 4A
ensemble (E039 it75 + E045 it50 + E045 it75), E049 it150 (Stage 5), E050
it75 (Final A).

Version 13: the clearance's first frame moves the player by the previous
action (input acts one frame late), later frames by the candidate action.

Shield horizon re-checked under version 13 on the selection seeds 900-1019
(Final A, E050 it75): K 2 90/120, K 3 101/120, K 4 96/120, no shield 42/120.

| Stage | V017 (v12, shield 3) | V019 (v13, shield 3) |
| --- | ---: | ---: |
| Stage 1 | 240/240 | 240/240 |
| Stage 2 | 238/240 | 239/240 |
| Stage 3 | 231/238 | 238/239 |
| Stage 4A | 181/231 (78%) | 233/238 (98%) |
| Stage 5 | 139/181 (77%) | 232/233 (99.6%) |
| Final A | 57/139 (41%) | 186/232 (80%) |
| Complete | 57 (23.75%) | 186 (77.5%) |

Six random replays (`replays/`): all play back naturally in the port's
checker (0 deaths, 0 bombs); four identically on the retail executable,
two desync in Stage 1 on the retail host (its known problem).
