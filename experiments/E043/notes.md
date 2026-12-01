# E043: chained Stages 1-3 with long rewinds

Config: [configs/e043_easy_chain123_rewinds.toml](../../configs/e043_easy_chain123_rewinds.toml).
E041 with up to 30 rewinds per episode (resume points kept); warm start
E041 final. Stopped at iteration 121 (7.4M decisions).

Sampled per 20 iterations: Stage 1-3 cleared 7/21, 10/26, 14/25, 12/27,
12/26; Stage 2 passed 65-86%.

120 chained runs (seeds 3000-3119, `route_eval.py --stages 3`, T 0.5):

| Member | Pass S1 | Pass S2 | Pass S3 | Clear 1-3 |
| --- | ---: | ---: | ---: | ---: |
| E041 final | 105/120 | 87/105 | 71/87 | 71/120 (59%) |
| E043 it50 | 111/120 | 75/111 | 56/75 | 56/120 (47%) |
| E043 it75 | 94/120 | 62/94 | 53/62 | 53/120 (44%) |
| E043 it100 | 108/120 | 75/108 | 63/75 | 63/120 (53%) |

Long rewinds did not help Stages 1-3; E041 final stays the member.

Scalar observation entries at stage starts (`TH08_DUMP_SCALARS=1 th08_play`):
practice starts have the human/youkai gauge at 0 and the youkai flag set;
story runs reach 4A with the gauge at 0.15 and the flag clear, Stage 5 and
Final A with the gauge full. The gauge varies within every stage, so this
was left as it is.
