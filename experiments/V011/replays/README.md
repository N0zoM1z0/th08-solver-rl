# V011 replays

| File | Policies | Run | Result |
| --- | --- | --- | --- |
| `easy-scarlet-complete-seed2116.rpy` | E035 it150 (Stages 1-3), E039 it75 (4A), E032 it100 (Stage 5), E040 it75 (Final A), sampled at T 0.5 | Easy, Scarlet Team, story mode from Stage 1, game seed 2116 | Final A cleared, no miss, no bomb; 114,946 frames; end score 70,112,287 |

The first complete Easy run (December 1, 2026). Played back on the retail
`th08.exe` 1.00d in the native retail host (`build/retail_host/th08replay`):
the six stages end with the same scores as in the port (1,909,958,
6,709,233, 13,802,591, 25,411,849, 37,446,857, 70,112,287), 0 deaths and
0 bombs, ending in the game's ending (state 7). The port's checker
(`th08_replay_check`) plays it back naturally to the end, 0 death rows,
0 bomb-input rows, the same stage-end scores. Not yet played under Wine.

Reproduce (policy files are not tracked; export them from the checkpoints
with `ActorCritic.load_expanding` + `export`):

    build/rel/th08_play _reference/game/th08/th08.dat s123-e035-it150.bin \
      --seed 2116 --stage 0 --stages 6 --max-frames 400000 --decision-frames 1 \
      --sample --temperature 0.5 --member 3=s4a-e039-it75.bin \
      --member 5=s5-e032-it100.bin --member 6=fa-e040-it75.bin --replay-out x.rpy
