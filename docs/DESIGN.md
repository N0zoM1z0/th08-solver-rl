# Design

Why this project learns a policy instead of searching one, how the approach
of th075-solver carries over to TH08, and what is genuinely harder here.
Written November 30, 2026, before any code; facts below were checked against
the retail executable and the source reconstruction. What was actually
built differs in places: see [What was built](#what-was-built) at the end.

## Two ways to play TH08

The earlier [th08-solver](https://github.com/N0zoM1z0/th08-solver) is an
online MPC: at every committed step it forks complete futures of the game
with the true RNG and keeps an input only when a full future survives. Its
strength comes from two places:

- **Future information at decision time.** A forked rollout knows exactly
  what every bullet will do, because it *is* the future.
- **Hand-written TH08 knowledge.** Per-card phase plans, road hints keyed by
  stage, sub, boss timer and ECL instruction pointer, item-pool and
  time-orb economics, capture reserves.

[th075-solver](https://github.com/N0zoM1z0/th075-solver) works the other way.
It also reads game state from memory, so the difference is not "memory versus
pixels". The difference is where competence comes from and what the agent
may use while playing:

| | th08-solver (MPC) | This project (RL) |
| --- | --- | --- |
| Information at play time | complete true-RNG futures | the current frame, as a player sees it |
| Source of competence | hand-written planners, plans and hints | learned from large amounts of simulated play |
| TH08-specific code | throughout the planner | one thin adapter: state to observation, action to keys |
| Where domain knowledge goes | controllers | observation, reward and start-state design |

What th075-solver established, and what this project reuses:

1. **The game is the simulator.** The retail executable runs natively in a
   32-bit Linux process with null graphics, sound and input devices and a
   virtual clock: much faster than real time, many processes in parallel.
2. **`fork()` is an exact savestate.** Episodes can start anywhere (mid-stage,
   at a given spell card, after a curriculum), each with its own RNG state.
3. **Worker-side inference.** Workers run the exported policy in C and write
   transitions to shared memory, so collection needs no per-step messages.
4. **Closing the loop on retail.** Replays the host records play back on the
   unmodified game under Wine with identical outcomes.

## Feasibility facts

Checked on the retail `th08.exe` (SHA-256 `330fbdbf…d924`, identical to the
reconstruction's 1.00d target) and the reconstruction sources under
`_reference/th08/src/`:

| Fact | Consequence |
| --- | --- |
| Imports from the same 9 DLLs as TH075 (KERNEL32, USER32, GDI32, WINMM, ADVAPI32, ole32, d3d8, DINPUT8, DSOUND), 156 functions vs TH075's 158 | the TH075 runtime's stub approach applies almost unchanged |
| Fixed base `0x400000`, relocations stripped | the image is mapped at its base, as for TH075 |
| Keyboard input through DirectInput `GetDeviceState` (`Global.cpp`, `Controller::GetInput`) | one 256-byte key array per frame is the whole input interface |
| Stage loading runs on a sub thread (`Supervisor::ThreadStart` → `GameplaySetupThread`); BGM has its own thread | the host runs the loading thread synchronously and never starts the BGM thread |
| RNG is a 16-bit-seed LCG (`Rng::GetRandomU16`); the seed is `totalPlayTime` at startup; replays store each stage's `rngSeed` (`ReplayManager.cpp`) | a forked episode may set its own seed and its replay still plays back on retail |
| Pools: 0x601 bullets, 256 lasers, 481 enemies, 2097 items | the observation must summarize thousands of objects |
| The reconstruction commits 111 `.rpy` files with retail trace fingerprints (`tests/fixtures/replays/`) | a ready-made acceptance test for the host |

## Simulator choice

Two candidates exist:

- **A. Retail PE host** (TH075 style): the original machine code, exact by
  construction. The reconstruction serves as the map of addresses and field
  offsets.
- **B. The reconstruction's Linux port**, headless: the old solver's "Native".
  The port matches retail on 108 recordings and 12,311,460 calculations, bit
  for bit.

A was chosen first, because a learning agent explores states human
recordings never reach and exploits any place where the simulator differs
from the game. The host was built the same day (`retail_host/`,
[RETAIL_HOST.md](RETAIL_HOST.md)): it boots th08.exe and plays the replay
corpus, but only 80 of 108 recordings reproduce their stage-end scores, and
the cause was not found within the time the owner wanted to spend.

**Chosen: B** (November 30, 2026, owner: use the port if the retail host does
not work out; the MPC used it too). The headless session of th08-solver
(vendored in `third_party/th08`) reproduced the recordings the retail host
failed, creates a stage in about 34 ms and runs at roughly 30,000 to 50,000
frames per second per core because it skips the draw chain: about ten times
the retail host. Exported replays can still be checked on retail under Wine.

## What is harder than TH075

1. **Observation size.** TH075 has two fighters and a few projectiles; a
   510-value vector and an MLP were enough. TH08 has up to 1,537 bullets,
   256 lasers (curvy lasers are chains of nodes), 481 enemies and 2,097
   items, against a hitbox a few pixels wide. Plan: a *screen-equivalent*
   observation made of
   - an egocentric hazard raster around the player drawn from true hitboxes,
     with one or two channels extrapolated by current velocity;
   - a coarse whole-field raster;
   - HUD scalars: position, lives, bombs, power, focus, boss position and
     health bar, spell timer.

   A small CNN evaluated in the worker costs more than TH075's MLP and is the
   main throughput risk.
2. **The observation boundary.** TH075's rule was "no CPU AI internal
   state". Here: no ECL instruction pointers or timelines, no RNG state, no
   script variables, no future frames. A critic used only in training may
   see privileged state (asymmetric actor-critic); the deployed actor may not.
   This is the operational meaning of "not depending on TH08 runtime
   internals".
3. **Long horizon, rare deaths.** A stage is over ten thousand frames, a full
   run over a hundred thousand. Most deaths, however, are decided within a
   second or two, and in TH08 spell cards and nonspells time out, so a clear
   only requires surviving (TH075 Story required beating the boss). Start
   states follow TH075's Story lessons:
   - fork start points at every spell card and road section, reached by play
     with a warm-up policy, never by writing state;
   - rewind a few seconds before a miss and train that segment again;
   - a random RNG seed per episode so the policy cannot memorize one run.
4. **Objective order.** Survival first (no misses; bombs allowed at first),
   score later. The old solver's lessons show that score is dominated by
   point-item and gauge economics, a much harder target for a reactive
   policy.
5. **Many patterns.** One shared policy, fine-tuned per card where it falls
   short, deployed as a bundle (TH075 Story went from per-stage to per-card
   members to reach 92.5%).

## Risks

- **Throughput is unmeasured.** TH075 Lunatic Arcade took about 2.2 hours on
  16 cores; a TH08 frame and its observation are both heavier.
- **Reactive limits.** Some Lunatic survival cards need positioning or
  streaming planned ahead; a frame stack, a recurrent core or per-card
  members may be needed.
- **Port fidelity off the human distribution.** The port is validated on
  human recordings; replays of agent play should be spot-checked on retail.

## Relation to th08-solver

Its Wine tooling for seed capture and retail replay playback can be reused
for verification. Its traces could later serve as demonstrations. The deployed
policy stays reactive: no lookahead at play time.

## What was built

As of December 1, 2026 (details in [HANDOFF.md](HANDOFF.md)):

- **Simulator: the headless port (B)**, not the retail host; the retail
  host verifies replays.
- **Observation: object lists, not rasters.** The nearest 64 bullets, 8
  lasers, 8 enemy bodies, 8 enemies with motion and 8 items, an 8x8 bullet
  density grid, HUD scalars, the previous action, and per action a
  clearance (each of the 18 actions held for 24 frames against hazards
  moving as the screen shows: velocity, turning, laser rotation, the
  one-frame input delay) and escapes (whether follow-up actions stay
  clear). 800 values in all (protocol 15). The clearance is a short
  extrapolation of visible motion, not knowledge of the future: a change
  that has not started (a laser that begins rotating when it fires) is not
  in it.
- **Network: an MLP** (2 x 256, separate actor and critic) evaluated in the
  worker; no CNN, no recurrence, no privileged critic.
- **Members per stage group and difficulty**: Stages 1-3, 4A, Stage 5 and
  Final A, trained from practice starts (Stages 1-3 mostly from story
  runs) with rewinds to snapshots before misses.
- **The shield**: a hand-written rule on the policy's logits that rules out
  actions the clearance predicts to touch a hazard within 3 frames, then
  actions without escapes, then actions passing within 2 px, each only when
  another action avoids it. It is applied in evaluation and, for the newer
  members, in training as well (workers and the PPO update). With it Easy
  completes 87.9% of runs (V028), without it 12.1% (V020).
