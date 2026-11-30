# E006 replays

| File | Policy | Episode | Result |
| --- | --- | --- | --- |
| `stage1-clear-it107-seed31.rpy` | E006 iteration 107, sampled (`th08_play --sample`) | Easy, Scarlet Team, Stage 1, game seed 31 | cleared, no miss, no bomb, 13,628 gameplay frames, end score 688,071 |

The first stage-start clear exported as a replay (November 30, 2026). It
plays back identically, with the same end score and frame count, in the
headless port (`th08_replay_check`, natural playback, 0 death rows) and on
the retail `th08.exe` in the native retail host (`retail_host/`
`th08replay`). It has not been played under Wine yet.

Reproduce: `build/rel/th08_play _reference/game/th08/th08.dat
runs/E006-easy-stage1-enemies/weights/policy-107.bin --seed 31 --sample
--replay-out x.rpy` (the policy file is not tracked).
