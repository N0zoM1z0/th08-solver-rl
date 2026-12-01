# E030: Stage 4A alone with the contact penalty

Config: [configs/e030_easy_stage4a_contact.toml](../../configs/e030_easy_stage4a_contact.toml).
E029's setting on Stage 4A alone (practice), warm start E029 iteration 150.
Stopped at iteration 100 (6.1M decisions).

| Iterations | Clears (sampled) | Mean frames | Penalty fired |
| --- | ---: | ---: | ---: |
| 1-20 | 6/48 | 15,256 | 0.33% |
| 21-40 | 24/49 | 18,066 | 0.24% |
| 41-60 | 29/54 | 19,355 | 0.24% |
| 61-80 | 16/51 | 16,082 | 0.23% |
| 81-100 | 25/55 | 18,321 | 0.21% |

Checkpoints on seeds 900-929 (practice 4A, T 0.5): iteration 50 6/30,
iteration 75 13/30 (mean 17,604 frames), iteration 100 11/30. E029's
three-stage network never cleared 4A in 140 iterations; one stage at a time
cleared it within 20.
