# E007: the whole Easy route, uniform start stages

Config: [configs/e007_easy_route.toml](../../configs/e007_easy_route.toml).
Episodes start at one of Scarlet Team's Easy route stages, chosen
uniformly: Stage 1 as a story run, Stages 2, 3, 4A, 5 and Final A in the
game's practice mode (power 112 at Stage 2, 128 later). Episodes end at the
first miss or the stage clear, with rewinds. Warm start from E006's
iteration 200. Stopped at iteration 216 (13.3M decisions) to weight the
start stages; E008 starts from the iteration 200 checkpoint.

Per 25 iterations, stage-start episodes: clears/episodes, mean frames.

| Iterations | Decisions | Stage 1 | Stage 2 | Stage 3 | Stage 4A | Stage 5 | Final A |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1-25 | 1.5M | 9/77, 8,699 | 0/75, 5,690 | 0/83, 1,393 | 0/68, 2,215 | 0/77, 2,527 | 0/81, 943 |
| 26-50 | 3.1M | 8/67, 8,034 | 0/73, 5,143 | 0/63, 1,635 | 0/58, 3,623 | 0/65, 2,709 | 0/60, 1,459 |
| 51-75 | 4.6M | 7/59, 7,537 | 0/66, 5,926 | 0/57, 1,888 | 0/77, 3,099 | 0/67, 2,971 | 0/60, 2,023 |
| 76-100 | 6.1M | 9/75, 8,894 | 3/69, 5,570 | 0/63, 1,794 | 0/57, 3,474 | 0/48, 2,901 | 0/55, 1,796 |
| 101-125 | 7.7M | 8/60, 8,401 | 7/66, 6,960 | 0/59, 1,810 | 0/67, 3,419 | 0/53, 2,909 | 0/45, 1,841 |
| 126-150 | 9.2M | 9/68, 8,880 | 4/56, 7,845 | 0/54, 2,155 | 0/61, 3,997 | 0/64, 3,150 | 0/57, 2,090 |
| 151-175 | 10.8M | 14/56, 9,463 | 1/57, 6,305 | 0/57, 2,094 | 0/64, 4,031 | 0/69, 2,906 | 0/64, 1,881 |
| 176-200 | 12.3M | 8/66, 8,312 | 10/51, 7,913 | 0/53, 1,888 | 0/68, 3,381 | 0/60, 3,254 | 0/65, 2,236 |

- Stage 1 kept its E006 level (10-25%); Stage 2 began to clear at about
  6M decisions and reached 10/51 (20%) in iterations 176-200.
- Stages 3, 4A, 5 and Final A never cleared. Stage 3 episodes died at
  1,000-2,100 frames in the opening waves with 100-200 bullets on screen
  while the player kept to the bottom edge (th08_play --practice, iteration
  79). Short episodes gave these stages a small share of the decisions
  (Stage 3 about 7%).
- Next (E008): start stages weighted towards the stages that do not clear.
