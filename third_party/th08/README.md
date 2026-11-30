# Imported TH08 game runtime

Copied on November 30, 2026 from
[th08-solver](https://github.com/N0zoM1z0/th08-solver) commit
`bf782474bf706afb80c6961bd7288c2e9d70020b` (`third_party/th08`), together with
its headless session. The rest of this file is that import's own description.

Source: https://github.com/N0zoM1z0/th08, branch `port/portable-64bit`,
commit `02ff72f29e7b4928f21c5a2fb0f57ffa0cec5415`
(re-synced 2026-10-21; previously `861bec9`, which diverged from retail replays).
Headless resource/input adapters and observational planner/replay hooks are tracked
alongside this import. The original research handoff remains local and is excluded
from published Git history.

This is an ordinary tracked source tree in th08-solver, not a submodule or an
independent Git repository. It retains the reconstructed game translation units,
native Linux compatibility headers/adapters, translation table and MIT license.
Upstream agent skills, workflows, reconstruction tooling, documentation and images
are omitted. Original game data are supplied separately and never distributed.

The solver's [headless build](../../cmake/Headless.cmake) replaces window/render
submission with CPU resource storage, exposes deterministic input/time, and makes
resource initialization synchronous. Gameplay and ANM update code remain in the
imported production translation units. `TH08_HEADLESS` selects the solver's
non-rendering adapters; the import also contains upstream portable/Linux changes.
The numerical profile uses native float32 with contraction disabled and no
fast-math. See the solver's [validation](../../docs/VALIDATION.md).
