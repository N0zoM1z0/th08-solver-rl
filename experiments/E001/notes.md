# E001: Easy Stage 1, survival reward only

Config: [configs/e001_easy_stage1.toml](../../configs/e001_easy_stage1.toml).
Scarlet Team, Easy, episodes from the Stage 1 start with a fresh seed each,
ending at the first miss or the stage clear. Reward: +0.01 per frame alive,
-5 at the miss. 15 workers, 61,440 decisions per iteration (2 frames each).

Stopped by hand at iteration 170 (10.4M decisions, about 8 minutes): it had
learned to survive but would never clear the stage.

| Iteration | Decisions | Mean episode frames | Longest |
| ---: | ---: | ---: | ---: |
| 1 (random) | 61k | 1,951 | 3,245 |
| 41 | 2.5M | 5,007 | 13,581 |
| 81 | 5.0M | 8,439 | 14,138 |
| 121 | 7.4M | 9,238 | 13,562 |
| 170 | 10.4M | about 6,500-9,000 | about 13,500 |

- Collection ran at about 160,000-200,000 frames per second on 15 workers;
  an iteration took about 2 s (0.6 s collect, 1.2 s update).
- No episode cleared the stage. A recorded human clear of Easy Stage 1
  takes 8,634 frames because the boss is shot down; here mean survival
  passed that length while the boss was barely damaged, so the boss timed
  out card by card and the episodes ended in misses at 13,000-14,000
  frames. With gamma 0.995 per decision (about 400 frames), nothing in the
  reward favoured shooting the boss.
- Next (E002): reward damage dealt to bosses (Easy Stage 1 bosses lose
  79,068 life in that human clear), a larger miss penalty, warm start from
  this run's iteration 150.
