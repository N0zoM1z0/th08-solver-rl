# Roadmap

Agreed with the owner on November 30, 2026, updated December 1, 2026.
Design rationale: [DESIGN.md](DESIGN.md); current numbers:
[RESULTS.md](RESULTS.md).

## Decisions

| Topic | Decision |
| --- | --- |
| Simulator | headless Linux port of the reconstruction (`third_party/th08`); the first choice, the retail PE host, is kept in `retail_host/` and verifies replays |
| Shot | Scarlet Team (Sakuya/Remilia) |
| Route | Stage 1, 2, 3, 4A, 5, Final A |
| Difficulty order | Easy, then Normal, then Lunatic (owner, December 1); Hard not yet |
| Objective | survival first (no miss, no bomb); score ignored for now |
| Shield | accepted by the owner (December 1) as a general rule on screen-visible hazards; guard against overfitting it: choose its parameters on other seeds than the evaluation's and check them across stages and difficulties |
| Compute | at most 16 CPU cores; never exhaust host memory |

## Steps

| Step | Status |
| --- | --- |
| 1. Retail host boots `th08.exe` into a stage | done (`retail_host/`) |
| 2. Retail host plays the replay corpus | 80/108; replaced by the headless port as the simulator (owner, November 30) |
| 3. Headless throughput | ~30,000-50,000 frames/s per core at Stage 1; ~8,000 decisions/s on 8 workers with the full observation |
| 4. PPO end to end on Easy Stage 1 | done (E005-E006) |
| 5. Easy complete runs without a miss | done: 87.9% with the shield (V028), 12.1% without (V020) |
| 6. Normal | 49.6% with the shield (V027); Final A is the barrier |
| 7. Lunatic | in progress: members trained for Final A (E058) and Stages 1-3 (E061); no complete-route evaluation yet |
| 8. Hard, other teams | not started |
| 9. Replay check on the real game | native retail host: every sampled complete run except a few known host desyncs plays back identically; Wine playback not done |
