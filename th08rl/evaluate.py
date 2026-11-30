"""Evaluates an exported policy on episodes with seeds disjoint from training.

Usage: python -m th08rl.evaluate <run-dir or policy .bin> [--episodes N] [--greedy]
         [--workers N] [--seed N] [--difficulty N] [--shot N] [--stage N] [--stages N]

Episodes come from workers seeded with --seed (training runs use their
[train] seed, 1 by default); each worker plays until the requested number of
episodes has ended, and unfinished episodes are discarded."""
import argparse
import json
import shutil
import tempfile
import tomllib
from pathlib import Path

import numpy as np

from . import protocol as P
from .pool import WorkerPool

ROOT = Path(__file__).resolve().parent.parent


def evaluate(policy: Path, *, episodes: int, greedy: bool, workers: int, seed: int, difficulty: int, shot: int,
             stage: int, stages: int, decision_frames: int, max_frames: int, dat: Path, steps: int = 4096):
    work = Path(tempfile.mkdtemp(prefix="th08eval-", dir=ROOT / "run"))
    try:
        weights = work / "weights"
        weights.mkdir()
        version = 1
        shutil.copy(policy, weights / f"policy-{version}.bin")
        # The exported file carries its own version; the worker checks shape only.
        pool = WorkerPool(workers, binary=ROOT / "build/rel/th08_worker", dat=dat.resolve(), work_dir=work,
                          weights_dir=weights.resolve(), capacity=2 * steps + 64, seed=seed,
                          difficulty=difficulty, shot=shot, stage=stage, stages=stages,
                          decision_frames=decision_frames, max_frames=max_frames)
        try:
            ends = []
            per_worker = -(-episodes // workers)
            done = np.zeros(workers, int)
            while done.min() < per_worker:
                for w, recs in enumerate(pool.collect(version, steps, greedy)):
                    e = recs[recs["done"] == 1]
                    take = e[:max(0, per_worker - done[w])]
                    done[w] += len(e)
                    ends.append(take)
        finally:
            pool.close()
    finally:
        shutil.rmtree(work, ignore_errors=True)
    ends = np.concatenate(ends)[:episodes]
    out = {"episodes": len(ends), "greedy": greedy, "seed": seed}
    for code, name in P.OUTCOME_NAMES.items():
        out[name] = int(np.sum(ends["outcome"] == code))
    out["clear_rate"] = out["clear"] / max(len(ends), 1)
    out["frames_mean"] = float(ends["episode_frames"].mean())
    out["frames_median"] = float(np.median(ends["episode_frames"]))
    miss = ends[ends["outcome"] == P.OUTCOME_MISS]
    if len(miss):
        out["miss_frames"] = sorted(int(f) for f in miss["episode_frames"])
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("target", help="run directory (uses weights/final.bin), a policy .bin or a checkpoint .pt")
    ap.add_argument("--episodes", type=int, default=60)
    ap.add_argument("--greedy", action="store_true")
    ap.add_argument("--workers", type=int, default=15)
    ap.add_argument("--seed", type=int, default=1000)
    ap.add_argument("--difficulty", type=int)
    ap.add_argument("--shot", type=int)
    ap.add_argument("--stage", type=int)
    ap.add_argument("--stages", type=int)
    ap.add_argument("--out")
    args = ap.parse_args()
    target = Path(args.target)
    env = {}
    if target.is_dir():
        env = tomllib.loads((target / "config.toml").read_text())["env"]
        policy = target / "weights" / "final.bin"
    else:
        policy = target
        cfg = target.parent.parent / "config.toml"
        if cfg.exists():
            env = tomllib.loads(cfg.read_text())["env"]
    if policy.suffix == ".pt":
        # A checkpoint, possibly from an older observation layout: expand and export it.
        import torch
        from .model import ActorCritic
        state = torch.load(policy, map_location="cpu")["model"]
        hidden = state["pi.0.weight"].shape[0]
        layers = sum(1 for k in state if k.startswith("pi.") and k.endswith(".weight")) - 1
        model = ActorCritic(P.OBS_DIM, P.N_ACTIONS, hidden=hidden, layers=layers)
        model.load_expanding(state)
        exported = ROOT / "run" / f"eval-{policy.parent.parent.name}-{policy.stem}.bin"
        model.export(exported, 1)
        policy = exported
    pick = lambda k, d: getattr(args, k) if getattr(args, k) is not None else env.get(k, d)
    result = evaluate(policy, episodes=args.episodes, greedy=args.greedy, workers=args.workers, seed=args.seed,
                      difficulty=pick("difficulty", 0), shot=pick("shot", 2), stage=pick("stage", 0),
                      stages=pick("stages", 1), decision_frames=env.get("decision_frames", 2),
                      max_frames=env.get("max_frames", 20000),
                      dat=ROOT / env.get("dat", "_reference/game/th08/th08.dat"))
    result["policy"] = str(policy)
    print(json.dumps(result))
    if args.out:
        Path(args.out).write_text(json.dumps(result, indent=1) + "\n")


if __name__ == "__main__":
    main()
