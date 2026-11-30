# E010: Stage 4A member

Config: [configs/e010_easy_stage4a.toml](../../configs/e010_easy_stage4a.toml).
Every episode starts Easy Stage 4A in practice mode; warm start from E008's
iteration 150. Stopped at iteration ~133 (8.2M decisions) to add side-wall
shaping (E011).

- No clear in ~2,000 stage-start episodes. Mean survival rose from ~3,900
  to ~4,900-5,300 frames; the longest episode never passed ~8,300 frames.
- Sampled play of iteration 38 (seeds 201-210): seven misses in the road
  (2,500-4,200 frames), one ram by the boss's familiars (19 bodies), two in
  spell card 54 at 7,700-8,300 frames with 430+ bullets and the boss at
  ~2,000 of 15,900 life.
- At spell card 54 (iteration ~110, three seeds) the player sat in the
  bottom-right corner (x 356-376, y 428-432) and was hit by one of the
  slow (~1 px/frame), small (4x4) bullets of a diagonal sweep towards that
  corner. Side-wall pinning is a recurring failure (E004's greedy policy,
  E005's top-right rams): E011 adds a potential-based side-wall shaping.
