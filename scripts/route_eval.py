#!/usr/bin/env python3
"""Complete-run evaluation of a policy or a per-stage bundle with th08_play.

Each run is a story run from Stage 1 with its own game seed, played to the
first miss or the sixth stage clear (Final A or B), or --stages clears. Reports how far the runs
got: the stage of the miss and the clears.

Usage: scripts/route_eval.py <default-policy.bin> [--member STAGE=FILE ...]
         [--seeds A-B] [--jobs N] [--difficulty N] [--greedy] [--out FILE]
"""
import argparse
import json
import subprocess
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
STAGES = {0: "Stage 1", 1: "Stage 2", 2: "Stage 3", 3: "Stage 4A", 4: "Stage 4B", 5: "Stage 5", 6: "Final A",
          7: "Final B", 8: "Extra"}


def run(seed, args, work):
    cmd = [str(ROOT / "build/rel/th08_play"), str(ROOT / "_reference/game/th08/th08.dat"), str(Path(args.policy).resolve()),
           "--seed", str(seed), "--stage", "0", "--stages", str(args.stages), "--difficulty", str(args.difficulty),
           "--max-frames", "400000", "--every", "100000000", "--decision-frames", str(args.decision_frames)]
    if not args.greedy:
        cmd += ["--sample", "--temperature", str(args.temperature)]
    if args.shield:
        cmd += ["--shield", str(args.shield)]
    if args.anti_trap:
        cmd += ["--anti-trap"]
    if args.shield_margin:
        cmd += ["--shield-margin", str(args.shield_margin)]
    for m in args.member:
        st, paths = m.split("=", 1)  # several comma-separated files: an ensemble
        cmd += ["--member", f"{st}=" + ",".join(str(Path(p).resolve()) for p in paths.split(","))]
    # Each run gets its own working directory: the game reads and writes
    # th08.cfg and score.dat there, and parallel runs sharing one directory
    # read each other's half-written files.
    d = work / f"seed-{seed}"
    d.mkdir(parents=True, exist_ok=True)
    out = subprocess.run(cmd, capture_output=True, text=True, cwd=d, timeout=3600).stdout.splitlines()
    end = [l for l in out if l.split()[1:2] and l.split()[1] in ("MISS", "CLEAR", "TIMEOUT")]
    clears = sum(1 for l in out if l.split()[1:2] == ["clear"])
    last = end[-1].split() if end else ["0", "ERROR"]
    stage = int(last[last.index("stage") + 1]) if "stage" in last else -1
    return {"seed": seed, "result": last[1], "frames": int(last[0]), "stage": stage, "stage_clears": clears}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("policy")
    ap.add_argument("--member", action="append", default=[])
    ap.add_argument("--seeds", default="1000-1059")
    ap.add_argument("--jobs", type=int, default=15)
    ap.add_argument("--difficulty", type=int, default=0)
    ap.add_argument("--greedy", action="store_true")
    ap.add_argument("--temperature", type=float, default=1.0, help="sampling temperature (without --greedy)")
    ap.add_argument("--decision-frames", type=int, default=1)
    ap.add_argument("--shield", type=int, default=0,
                    help="th08_play --shield K: rule out actions predicted to touch a hazard within K frames (not RL)")
    ap.add_argument("--anti-trap", action="store_true", help="with --shield: also rule out actions without escapes")
    ap.add_argument("--shield-margin", type=float, default=0.0,
                    help="with --shield: then also actions passing closer than this many px within 8 frames")
    ap.add_argument("--stages", type=int, default=6, help="stage clears that end a run (6: the whole route)")
    ap.add_argument("--out")
    args = ap.parse_args()
    a, b = (int(x) for x in args.seeds.split("-"))
    work = ROOT / "run" / "route-eval"
    work.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(lambda s: run(s, args, work), range(a, b + 1)))
    reached = Counter(r["stage_clears"] for r in results)
    summary = {"runs": len(results), "complete": sum(r["result"] == "CLEAR" for r in results),
               "stages_cleared": {str(k): reached[k] for k in sorted(reached)},
               "miss_stage": dict(Counter(STAGES.get(r["stage"], str(r["stage"])) for r in results
                                          if r["result"] == "MISS")),
               "policy": args.policy, "members": args.member, "greedy": args.greedy,
               "temperature": args.temperature, "seeds": args.seeds}
    print(json.dumps(summary))
    if args.out:
        Path(args.out).write_text(json.dumps({"summary": summary, "runs": results}, indent=1) + "\n")


if __name__ == "__main__":
    main()
