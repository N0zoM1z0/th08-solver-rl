# The shield's safety margin

`--shield-margin PX`: after the contact and anti-trap rules, actions passing
closer than PX px to a hazard within 8 frames are ruled out when another
keeps that distance. Motivation: with the anti-trap rule, 7 of 10 traced
Normal Final A misses (seeds 1400-1413) came in its last card (spell 144)
after actions predicted clear but grazing at 0-0.3 px; a forecast error of a
pixel or a bullet spawning nearby then hits.

Chosen on the selection seeds 1100-1219 (Normal Final A, E055 it75, shield
3 + anti-trap): no margin 57/120, 1 px 71/120, 2 px 73/120. 2 px kept, not
tuned further.

Held-out seeds 1340-1459 (never used before), T 0.5, practice starts:

| Stage | Member | Anti-trap | Anti-trap + 2 px |
| --- | --- | ---: | ---: |
| Normal Final A | E055 it75 | 51/120 | 77/120 |
| Easy Final A | E050 it75 | 101/120 | 108/120 |
| Normal 4A | E056 it75 | 106/120 | 114/120 |

Complete runs on new seeds: V027 (Normal, 7840-8079) and V028 (Easy,
5060-5299).

## V027 (Normal) and V028 (Easy): complete runs, shield 3 + anti-trap + 2 px

| Stage | Normal V025 | Normal V027 | Easy V026 | Easy V028 |
| --- | ---: | ---: | ---: | ---: |
| Stage 1 | 240/240 | 240/240 | 240/240 | 240/240 |
| Stage 2 | 240/240 | 239/240 | 240/240 | 240/240 |
| Stage 3 | 236/240 | 235/239 | 240/240 | 240/240 |
| Stage 4A | 210/236 (89%) | 211/235 (90%) | 240/240 | 240/240 |
| Stage 5 | 198/210 (94%) | 201/211 (95%) | 240/240 | 240/240 |
| Final A | 83/198 (42%) | 119/201 (59%) | 196/240 (82%) | 211/240 (88%) |
| Complete | 83 (34.6%) | 119 (49.6%) | 196 (81.7%) | 211 (87.9%) |

Seeds: V027 7840-8079 (Normal), V028 5060-5299 (Easy), both new. Seven
random replays (four Normal, three Easy, `replays/`) all identical on the
retail th08.exe and natural in the port's checker.
