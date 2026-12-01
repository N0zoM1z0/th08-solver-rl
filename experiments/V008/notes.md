# V008: complete Easy runs with per-stage members for every stage

60 runs, seeds 2000-2059, T 0.5, per-frame, observation version 11:
E026 iteration 200 (Stages 1-3), E030 iteration 75 (4A), E032 iteration 100
(Stage 5), E033 iteration 75 (Final A).

| Stage | Passed | V007 |
| --- | ---: | ---: |
| Stage 1 | 52/60 (87%) | 53/60 (88%) |
| Stage 2 | 26/52 (50%) | 25/53 (47%) |
| Stage 3 | 12/26 (46%) | 19/25 (76%) |
| Stage 4A | 2/12 | 0/19 |
| Stage 5 | 1/2 | - |
| Final A | 0/1 | - |

No complete run; one run reached Final A for the first time. Stage 3 fell
from 76% to 46% with the same member (E026 was trained with version 10;
version 11 changes the clearance values it sees). Stages 2 and 3 end 40 of
the 60 runs: E035 retrains Stages 1-3 with version 11 and the contact
penalty. 4A passed 2 of 12 in story runs against 11/30 from practice.
