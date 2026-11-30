# B001: behaviour cloning from Scarlet Team replays

Tools: `th08_extract` (env/extract.cpp) plays a replay back in the headless
session and records the worker's observation and the recorded input as an
action every 2 frames (dialogue, non-alive frames and the 60 frames before
each miss are dropped); `th08rl.bc` trains the actor with cross-entropy.

Data (November 30, 2026): the nine Scarlet Team recordings of the
reconstruction's corpus (Easy to Lunatic, Final A and B, Extra; 427k
samples) and th08-solver's NMNB Scarlet records (Lunatic complete run and
Extra; three Lunatic files turned out to be near duplicates of one run and
were all used in this first fit). 640k training samples; one Easy run
(`th8_ud2b6c.rpy`, 44k samples) held out.

- Held-out action accuracy 85% after 6 epochs (training 76%; the most
  frequent action, focused standing, is 31%). Human Easy play is 76%
  focused and 35% motionless.
- Played alone (th08_play, seeds 1-4) the cloned policy is poor: Stage 1
  misses at 1,358-3,417 frames sampled and at frame 1,249 greedy (all
  seeds, one bullet on screen); Stage 3 practice at 484-976 frames. The RL
  members are far better (E009 Stage 3: 5,000-6,000 frames on average and
  first clears), so cloning was not used as an initialization for now.
