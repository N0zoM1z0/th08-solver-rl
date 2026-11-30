# E008: Easy route with weighted start stages

Config: [configs/e008_easy_route_weighted.toml](../../configs/e008_easy_route_weighted.toml).
E007 with start stages weighted towards the stages that never cleared
(Stage 3 and Final A 3/12 each, 4A and 5 2/12, Stages 1 and 2 1/12), warm
start from E007's iteration 200. Stopped at iteration 164 (10.1M
decisions); E009 starts from the iteration 150 checkpoint.

Per 25 iterations, stage-start episodes: clears/episodes, mean frames.

| Iterations | Decisions | Stage 1 | Stage 2 | Stage 3 | Stage 4A | Stage 5 | Final A |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1-25 | 1.5M | 5/43, 8,858 | 3/29, 7,760 | 0/97, 2,554 | 0/65, 3,531 | 0/74, 3,058 | 0/119, 2,310 |
| 26-50 | 3.1M | 4/31, 8,826 | 3/33, 7,341 | 0/114, 2,606 | 0/60, 3,656 | 0/67, 3,129 | 0/97, 2,685 |
| 51-75 | 4.6M | 5/29, 8,660 | 3/32, 6,959 | 0/92, 3,154 | 0/63, 4,010 | 0/65, 2,912 | 0/103, 2,643 |
| 76-100 | 6.1M | 2/24, 8,683 | 4/31, 7,995 | 0/95, 3,249 | 0/50, 3,971 | 0/57, 3,195 | 0/92, 2,926 |
| 101-125 | 7.7M | 10/35, 9,495 | 1/26, 6,452 | 0/98, 3,367 | 0/72, 4,087 | 0/60, 3,395 | 0/79, 2,936 |
| 126-150 | 9.2M | 7/25, 9,591 | 5/39, 8,277 | 0/77, 3,229 | 0/60, 3,692 | 0/66, 3,425 | 0/82, 2,760 |

- Stages 1 and 2 kept clearing with fewer episodes (Stage 1 up to 10/35).
- Stages 3, 4A, 5 and Final A never cleared. Their mean survival rose a
  little in the first 75 iterations (Stage 3 from ~1,900 in E007 to ~3,300
  frames, mostly deaths at the midboss) and then stayed flat.
- th08_play (iteration 67): the policy chooses a focused action in 52-60%
  of decisions and stands still in 3-12%, so the lack of progress is not a
  missing use of focus.
- Next (E009): a Stage 3 member trained on Stage 3 alone.
