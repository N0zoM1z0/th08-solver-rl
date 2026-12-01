# E037: Final A alone with 30 rewinds

Config: [configs/e037_easy_final_a_rewinds.toml](../../configs/e037_easy_final_a_rewinds.toml).
E036 with up to 30 rewinds per stage-start episode (was 3); warm start
E036 iteration 50. Stopped at iteration 157 (9.6M decisions).

- Fresh episodes (from the stage start): no clears; mean frames 6,326 /
  8,184 / 8,590 / 12,104 / 9,174 / 8,866 / 12,485 per 20 iterations.
- Rewound episodes: ~220-300 per 20 iterations; the first Final A clear
  came from one in iterations 121-140.
- A one-worker check (iteration ~100, 60 episodes): rewound chains ended at
  stage frames up to ~27,000, mostly 24,000-26,700, in spell 143: a
  survival card (boss life stays full), the misses at 58-64% of its time
  left, 220-340 bullets, 4-8 lasers (static: angle change 0); the hits came
  from fast bullets (~5 px/frame).
- th08_play now has --rewinds N (the worker's scheme). Replaying seed 6001
  showed why chains ended there: a woken snapshot took its next one only
  240 frames later, so a miss within 240 frames of a resume left no
  snapshot. Keeping the resume point as a snapshot, the same chain cleared
  Final A at frame 30,900 after 20 rewinds. E038 does this in the worker.
