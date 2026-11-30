# Retail host (experimental)

`retail_host/` runs the unmodified Japanese `th08.exe` 1.00d (SHA-256
`330fbdbf…d924`) natively in a 32-bit Linux process. It was the first
simulator choice ([DESIGN.md](DESIGN.md#simulator-choice)) and was set aside
on November 30, 2026 in favour of the headless Linux port. It is kept because
it works far enough to be useful for retail-side checks later.

## How it works

Derived from the TH075 host of
[th075-solver](https://github.com/N0zoM1z0/th075-solver) (`host/runtime.c`):
the PE image is mapped at `0x400000`, its 156 imports are bound to stubs, FS
points at a fake TEB, Direct3D 8, DirectInput 8 and DirectSound are null
objects, and time is virtual. TH08-specific parts:

| Piece | What the host does |
| --- | --- |
| Imports | DSOUND is imported by ordinal (11, `DirectSoundCreate8`); the entry point comes from the PE header |
| Clock | `timeGetTime` advances 1000/60 ms per main-loop iteration; QPC advances 1000 counts at 59,999 Hz, so `GameWindow::Render` runs exactly one calculation per iteration |
| Loading threads | title, startup and stage setup threads cooperate with the main loop (`AnmManager::PreloadAnm` sleeps until the main thread services entries; the main thread polls `Supervisor::subthreadActive`). They run as coroutines on the host thread, resumed once per iteration, each with its own stack, SEH chain, TLS slots, last error and x87 control word. The BGM thread is not started |
| Files | paths resolve case-insensitively under the staged game directory, relative to a tracked current directory (the replay menu `_chdir`s into `replay/`) |
| Layout | `gen_layout.sh` compiles the reconstruction's headers for i386 and writes `th08_layout.h` |

## Results

- `th08boot` boots to the title in 67 frames, navigates Game Start, Easy and
  Scarlet Team, and plays a stage at about 2,000 to 3,000 frames per second
  per core (the draw chain runs against the null device).
- `th08replay` plays a replay from the title's Replay menu; `replay_suite.py`
  runs the reconstruction's 108 accepted recordings and compares every
  stage-end score with the manifest: **80 of 108 match exactly**, including
  complete Final A and Final B runs on all difficulties.
- In 24 of the 28 failures the first wrong stage is Stage 1 (then 2, 3 and 4A
  once each). The difference is deterministic: it does not change with the
  loading threads' x87 control word, with more scheduling steps per frame, or
  with the fill pattern of fresh heap blocks. The cause is not known.
- The headless port plays failing recordings (for example `th8_ud2cd5.rpy`,
  Normal Border Team) with every stage-end score matching.

Failing recordings: easy-4-b, easy-10-b, normal-0-b, normal-2-b, normal-6-b,
normal-11-b, hard-0-b, hard-3-b, hard-4-b, hard-9-b, lunatic-1-b,
lunatic-3-b, lunatic-8-b, lunatic-9-b, easy-1-a, easy-6-a, easy-11-a,
normal-1-a, normal-2-a, normal-6-a, normal-7-a, normal-9-a, hard-2-a,
hard-3-a, hard-8-a, lunatic-3-a, lunatic-6-a, lunatic-9-a.

## Usage

```sh
make -C retail_host                     # build/retail_host/th08boot, th08replay
retail_host/stage_game.sh <install> run/game
build/retail_host/th08boot run/game 20000 0 2   # Easy, Scarlet Team
python3 retail_host/replay_suite.py --jobs 12
```

`TH08_TRACE=1` logs host calls; `TH08_CORO_FPUCW`, `TH08_CORO_STEPS` and
`TH08_HEAP_FILL` were the diagnostics above.
