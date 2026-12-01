# V015: 240 new complete runs with a 4A ensemble

Seeds 2420-2659, T 0.5. As V014 but 4A played by an ensemble of E039 it75,
E045 it50 and E045 it75 (th08_play --member 3=a,b,c averages the logits).

Ensembles from practice starts (120 seeds, 900-1019, T 0.5):

| Stage | Single | Ensemble |
| --- | ---: | ---: |
| 4A | E039 it75 54/120 | E039 it75 + E045 it50 + E045 it75: 71/120 |
| Stage 5 | E042 it50 61/120 | E042 it50 + 75 + 100: 62/120 |
| Final A | E044 it75 25/120, E046 it50 26/120, E046 it75 23/120 | 3 members 30/120; 5 members 23/120 |
| Stages 1-3 (chained, seeds 3000-3119) | E041 final 71/120 | E041 final + 125 + 100: 66/120 |

Only 4A gained clearly.

Complete runs:

| Stage | V015 | V014 |
| --- | ---: | ---: |
| Stage 1 | 207/240 (86%) | 213/240 (89%) |
| Stage 2 | 158/207 (76%) | 164/213 (77%) |
| Stage 3 | 122/158 (77%) | 129/164 (79%) |
| Stage 4A | 75/122 (61%) | 70/129 (54%) |
| Stage 5 | 35/75 (47%) | 40/70 (57%) |
| Final A | 7/35 (20%) | 9/40 (22.5%) |
| Complete | 7 (2.9%) | 9 (3.75%) |

V014 and V015 together: 16 of 480 runs (3.3%). Six of the seven replays
verified on the retail executable; seed 2452 desyncs on the retail host in
Stage 1, as two V014 replays and 28 human ones do.
