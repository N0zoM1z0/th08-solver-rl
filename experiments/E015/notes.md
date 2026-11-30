# E015: Stage 5 member deciding every frame

Config: [configs/e015_easy_stage5_frame.toml](../../configs/e015_easy_stage5_frame.toml).
Every episode starts Easy Stage 5 in practice mode; per-frame decisions;
warm start from the per-frame Stage 4A member (E013 iteration 200).
Stopped at iteration 212 (13.0M decisions) after the mean fell back; the
member candidates are iterations 100-150.

Stage-start episodes (sampled play) per 30 iterations:

| Iterations | Decisions | Clears | Mean frames | Longest |
| --- | ---: | ---: | ---: | ---: |
| 1-30 | 1.8M | 0/226 | 3,992 | 13,316 |
| 31-60 | 3.7M | 0/155 | 4,899 | 15,258 |
| 61-90 | 5.5M | 0/137 | 5,775 | 15,457 |
| 91-120 | 7.4M | 0/129 | 7,133 | 19,957 |
| 121-150 | 9.2M | 0/123 | 6,725 | 18,263 |
| 151-180 | 11.1M | 0/123 | 6,220 | 19,188 |
| 181-210 | 12.9M | 0/130 | 4,909 | 19,025 |

- No Stage 5 clear. Mean survival rose from ~3,600 (E008's shared policy:
  ~3,000) to 7,000-8,400 frames around iterations 110-140, then fell to
  4,500-6,500. Longest episodes 15,000-20,000 frames (a human Easy clear
  takes ~18,000).
- V003 (iteration 113): low-temperature sampling (T 0.5: 8,364 frames)
  beats both sampled (~6,600) and greedy play (~4,700; 7 of 12 greedy runs
  miss at frame 1,558).
- Sampled deaths spread over the road (2,400-7,500 frames), the nonspells
  (~5,300) and the boss's cards 100-108 (11,300-16,600).
