# Roadmap

Agreed with the owner on November 30, 2026. Design rationale:
[DESIGN.md](DESIGN.md).

## Decisions

| Topic | Decision |
| --- | --- |
| Simulator | retail `th08.exe` (1.00d) in a native 32-bit Linux host, TH075 style |
| Shot | Scarlet Team (Sakuya/Remilia) |
| First difficulty | Easy, then upward |
| Objective | survival first; score ignored for now |
| Compute | at most 16 CPU cores; never exhaust host memory |

## Steps

| Step | Status | Decides |
| --- | --- | --- |
| 1. Host boots `th08.exe` to the title screen and into a stage | | the runtime approach works for TH08 |
| 2. Host plays the reconstruction's replay corpus with matching stage-end scores | | the host is exact enough to train in |
| 3. Throughput per core, with and without the draw chain | | observation and network budget |
| 4. Environment: Easy, Scarlet Team, Stage 1, survival reward, PPO end to end | | the pipeline works |
| 5. Easy complete runs (Stages 1 to Final) without a miss | | the method scales across stages |
| 6. Normal, Hard, Lunatic | | |
| 7. Retail replay check under Wine | | host results transfer to the real game |
