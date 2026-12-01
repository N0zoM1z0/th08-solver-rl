# V020: V019 without the shield (pure RL, observation version 13)

Same seeds (4580-4819), members and temperature as V019, no shield.

| Stage | V018 (v12, pure RL) | V020 (v13, pure RL) | V019 (v13, shield 3) |
| --- | ---: | ---: | ---: |
| Stage 1 | 229/240 (95%) | 228/240 (95%) | 240/240 |
| Stage 2 | 188/229 (82%) | 188/228 (82%) | 239/240 |
| Stage 3 | 168/188 (89%) | 175/188 (93%) | 238/239 |
| Stage 4A | 91/168 (54%) | 120/175 (69%) | 233/238 |
| Stage 5 | 56/91 (62%) | 88/120 (73%) | 232/233 |
| Final A | 10/56 (18%) | 29/88 (33%) | 186/232 |
| Complete | 10 (4.2%) | 29 (12.1%) | 186 (77.5%) |

Version 13 alone tripled the pure-RL complete runs (networks still trained
with version 12); the shield, on the same seeds, takes them from 12.1% to
77.5%.
