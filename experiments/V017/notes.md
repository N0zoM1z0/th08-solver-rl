# V017: the V016 policies with a shield

Seeds 4100-4339 (new), T 0.5, the V016 members, and `th08_play --shield 3`:
before sampling, actions whose clearance (the observation's own forecast:
each action held, bullets / enemies / lasers moving on as observed)
predicts a first contact within 3 frames are ruled out when another action
has none within 3 frames. This is a hand-written safety rule on top of the
learned policy, not part of the RL. It acted at ~2.4% of the decisions
(~2,700 of ~115,000 per complete run).

Why: in Final A's last card (spell 143), the decisions before nearly every
miss chose an action predicted to touch a bullet within 1-3 frames while
some action was clear for the whole 24-frame horizon.

Final A from its start (120 seeds, E044 it75): no shield 25/120, shield 2
34/120, 3 53/120, 4 47/120, 8 36/120.

| Stage | V016 (no shield) | V017 (shield 3) |
| --- | ---: | ---: |
| Stage 1 | 231/240 (96%) | 240/240 (100%) |
| Stage 2 | 191/231 (83%) | 238/240 (99%) |
| Stage 3 | 158/191 (83%) | 231/238 (97%) |
| Stage 4A | 83/158 (53%) | 181/231 (78%) |
| Stage 5 | 49/83 (59%) | 139/181 (77%) |
| Final A | 8/49 (16%) | 57/139 (41%) |
| Complete | 8 (3.3%) | 57 (23.75%) |

Six of the 57 replays exported (`replays/`, seeds chosen at random): all
six play back naturally in the port's checker (0 deaths, 0 bombs); four
play back identically on the retail executable, two desync in Stage 1 on
the retail host (as 5 of 22 agent replays and 28 of 108 human replays do).
