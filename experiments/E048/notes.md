# E048: chained Stages 1-3, learning rate 1e-4

Config: [configs/e048_easy_chain123_lr1e4.toml](../../configs/e048_easy_chain123_lr1e4.toml).
E041 final fine-tuned with the learning rate lowered from 3e-4 to 1e-4,
10M decisions (163 iterations, completed).

120 chained runs (seeds 3000-3119, `route_eval.py --stages 3`, T 0.5):

| Member | Pass S1 | Pass S2 | Pass S3 | Clear 1-3 |
| --- | ---: | ---: | ---: | ---: |
| E041 final | 105/120 | 87/105 | 71/87 | 71/120 (59%) |
| E048 it75 | 115/120 | 96/115 | 85/96 | 85/120 (71%) |
| E048 it150 | 116/120 | 95/116 | 82/95 | 82/120 (68%) |
| E048 final | 116/120 | 103/116 | 91/103 | 91/120 (76%) |
