#!/usr/bin/env python3
"""Single-stage evaluation of a policy with th08_play over a range of seeds.

Stage 0 starts a story run; later stages start practice mode. Reports
clears, mean frames and each episode's end, for greedy play or sampling at
a temperature.

Usage: scripts/stage_eval.py <policy.bin> --stage N [--seeds A-B] [--jobs N]
         [--greedy | --temperature T] [--decision-frames N] [--difficulty N]
         [--member STAGE=FILE[,FILE...]] [--binary TH08_PLAY]
"""
import argparse
import json
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def run(seed, args, work):
    cmd = [str(Path(args.binary).resolve()), str(ROOT / "_reference/game/th08/th08.dat"), str(Path(args.policy).resolve()),
           "--seed", str(seed), "--stage", str(args.stage), "--difficulty", str(args.difficulty), "--every", "100000000",
           "--decision-frames", str(args.decision_frames), "--max-frames", str(args.max_frames)]
    if args.stage > 0:
        cmd.append("--practice")
    if not args.greedy:
        cmd += ["--sample", "--temperature", str(args.temperature)]
    if args.shield:
        cmd += ["--shield", str(args.shield)]
    if args.anti_trap:
        cmd += ["--anti-trap"]
    if args.shield_margin:
        cmd += ["--shield-margin", str(args.shield_margin)]
    for m in args.member:
        st, paths = m.split("=", 1)
        cmd += ["--member", f"{st}=" + ",".join(str(Path(p).resolve()) for p in paths.split(","))]
    # Each run gets its own working directory: the game reads and writes
    # th08.cfg and score.dat there, and parallel runs sharing one directory
    # read each other's half-written files.
    d = work / f"seed-{seed}"
    d.mkdir(parents=True, exist_ok=True)
    out = subprocess.run(cmd, capture_output=True, text=True, cwd=d, timeout=3600).stdout.splitlines()
    end = [l.split() for l in out if l.split()[1:2] and l.split()[1] in ("MISS", "CLEAR", "TIMEOUT")]
    return {"seed": seed, "result": end[0][1] if end else "ERROR", "frames": int(end[0][0]) if end else 0}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("policy")
    ap.add_argument("--stage", type=int, required=True)
    ap.add_argument("--seeds", default="900-929")
    ap.add_argument("--jobs", type=int, default=15)
    ap.add_argument("--greedy", action="store_true")
    ap.add_argument("--temperature", type=float, default=1.0)
    ap.add_argument("--decision-frames", type=int, default=1)
    ap.add_argument("--shield", type=int, default=0,
                    help="th08_play --shield K: rule out actions predicted to touch a hazard within K frames (not RL)")
    ap.add_argument("--anti-trap", action="store_true", help="with --shield: also rule out actions without escapes")
    ap.add_argument("--shield-margin", type=float, default=0.0,
                    help="with --shield: then also actions passing closer than this many px within 8 frames")
    ap.add_argument("--difficulty", type=int, default=0)
    ap.add_argument("--max-frames", type=int, default=50000)
    ap.add_argument("--binary", default=str(ROOT / "build/rel/th08_play"), help="th08_play build to run (A/B tests)")
    ap.add_argument("--member", action="append", default=[],
                    help="STAGE=FILE[,FILE...]: play STAGE with this policy or ensemble (th08_play --member)")
    args = ap.parse_args()
    a, b = (int(x) for x in args.seeds.split("-"))
    work = ROOT / "run" / "stage-eval"
    work.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(lambda s: run(s, args, work), range(a, b + 1)))
    frames = [r["frames"] for r in results]
    print(json.dumps({"policy": args.policy, "stage": args.stage, "play": "greedy" if args.greedy else f"T={args.temperature}",
                      "episodes": len(results), "clears": sum(r["result"] == "CLEAR" for r in results),
                      "mean_frames": round(sum(frames) / len(frames)), "frames": frames,
                      "results": [r["result"][0] for r in results]}))


if __name__ == "__main__":
    main()
