# Roadmap

Agreed with the owner on November 30, 2026. Design rationale:
[DESIGN.md](DESIGN.md).

## Decisions

| Topic | Decision |
| --- | --- |
| Simulator | headless Linux port of the reconstruction (`third_party/th08`); first decision, the retail PE host, kept in `retail_host/` |
| Shot | Scarlet Team (Sakuya/Remilia) |
| First difficulty | Easy, then upward |
| Objective | survival first; score ignored for now |
| Compute | at most 16 CPU cores; never exhaust host memory |

## Steps

| Step | Status | Decides |
| --- | --- | --- |
| 1. Retail host boots `th08.exe` to the title screen and into a stage | done (retail_host/) | |
| 2. Retail host plays the replay corpus with matching stage-end scores | 80/108; replaced by the headless port (owner, November 30) | simulator: headless port |
| 3. Headless throughput per core | ~30,000-50,000 frames/s at Stage 1 | observation and network budget |
| 4. Environment: Easy, Scarlet Team, Stage 1, survival reward, PPO end to end | pipeline done; first stage-start clears in E005 (0.4%), E006 running | the pipeline works |
| 5. Easy complete runs (Stages 1 to Final) without a miss | | the method scales across stages |
| 6. Normal, Hard, Lunatic | | |
| 7. Retail replay check under Wine | | host results transfer to the real game |
