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
