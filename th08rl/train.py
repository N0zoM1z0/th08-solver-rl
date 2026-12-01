"""PPO training loop. Usage: python -m th08rl.train <config.toml> [--run-id ID]

A run lives in runs/<id>/: config.toml, log.csv (one row per iteration),
weights/ (exported policies the workers load) and checkpoints/."""
import argparse
import csv
import json
import shutil
import time
import tomllib
from dataclasses import fields
from pathlib import Path

import numpy as np
import torch

from . import protocol as P
from .model import ActorCritic
from .pool import WorkerPool
from .ppo import PPOConfig, RewardWeights, build_batch, contact_mask, ppo_update

ROOT = Path(__file__).resolve().parent.parent


def dataclass_from(cls, d: dict):
    names = {f.name for f in fields(cls)}
    unknown = set(d) - names
    if unknown:
        raise ValueError(f"unknown {cls.__name__} keys: {sorted(unknown)}")
    return cls(**d)


def episode_stats(streams) -> dict:
    """Outcome rates of episodes that started at the stage start; rewound
    episodes (started from a snapshot before a miss) are only counted."""
    ends = np.concatenate([s[s["done"] == 1] for s in streams]) if streams else np.zeros(0, P.RECORD)
    fresh = ends[ends["rewinds"] == 0]
    n = len(fresh)
    rewound = ends[ends["rewinds"] > 0]
    out = {"episodes": n, "rewound_episodes": int(len(rewound)),
           "rewound_clears": int(np.sum(rewound["outcome"] == P.OUTCOME_CLEAR))}
    if n:
        for code, name in P.OUTCOME_NAMES.items():
            out[f"{name}_rate"] = float(np.mean(fresh["outcome"] == code))
        out["episode_frames_mean"] = float(fresh["episode_frames"].mean())
        out["episode_frames_max"] = int(fresh["episode_frames"].max())
        # Per start stage (an episode ends in the stage it started in unless
        # it chains stages): episodes, clears, mean frames.
        for st in np.unique(fresh["stage"]):
            e = fresh[fresh["stage"] == st]
            out[f"s{int(st)}_eps"] = int(len(e))
            out[f"s{int(st)}_clears"] = int(np.sum(e["outcome"] == P.OUTCOME_CLEAR))
            out[f"s{int(st)}_frames"] = round(float(e["episode_frames"].mean()))
        # Story runs from Stage 1 by the stage they ended in (c*), and
        # practice-mode episodes by their start stage (p*).
        story = fresh[fresh["start_stage"] == 0]
        for st in np.unique(story["stage"]):
            e = story[story["stage"] == st]
            out[f"c{int(st)}_eps"] = int(len(e))
            out[f"c{int(st)}_clears"] = int(np.sum(e["outcome"] == P.OUTCOME_CLEAR))
        for st in np.unique(fresh["start_stage"]):
            if st == 0:
                continue
            e = fresh[fresh["start_stage"] == st]
            out[f"p{int(st)}_eps"] = int(len(e))
            out[f"p{int(st)}_clears"] = int(np.sum(e["outcome"] == P.OUTCOME_CLEAR))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("config")
    ap.add_argument("--run-id")
    args = ap.parse_args()
    cfg = tomllib.loads(Path(args.config).read_text())
    run_id = args.run_id or cfg["run"]["id"]
    run = ROOT / "runs" / run_id
    if run.exists():
        raise SystemExit(f"{run} exists")
    (run / "weights").mkdir(parents=True)
    (run / "checkpoints").mkdir()
    shutil.copy(args.config, run / "config.toml")

    env = cfg["env"]
    tr = cfg["train"]
    rw = dataclass_from(RewardWeights, cfg.get("reward", {}))
    ppo_cfg = dataclass_from(PPOConfig, cfg.get("ppo", {}))
    ppo_cfg.shield = int(cfg.get("env", {}).get("shield", 0))  # workers and update mask alike
    ppo_cfg.anti_trap = bool(cfg.get("env", {}).get("anti_trap", False))
    ppo_cfg.shield_margin = float(cfg.get("env", {}).get("shield_margin", 0.0))
    seed = int(tr.get("seed", 1))
    torch.manual_seed(seed)
    rng = np.random.default_rng(seed)
    threads = int(tr.get("update_threads", 16))
    torch.set_num_threads(threads)

    model = ActorCritic(P.OBS_DIM, P.N_ACTIONS, hidden=int(tr.get("hidden", 256)), layers=int(tr.get("layers", 2)))
    if tr.get("init_checkpoint"):
        state = torch.load(ROOT / tr["init_checkpoint"], map_location="cpu")
        if model.load_expanding(state["model"]):
            print(f"expanded the observation of {tr['init_checkpoint']} to {P.OBS_DIM}", flush=True)
    opt = torch.optim.Adam(model.parameters(), lr=ppo_cfg.lr, eps=1e-5)
    # Optional auxiliary imitation of demonstrations (th08_extract files).
    demos, demo_coef = None, 0.0
    if cfg.get("bc"):
        from .bc import load as load_demo
        bcfg = cfg["bc"]
        keep = set(bcfg.get("stages", range(9)))
        obs_l, act_l = [], []
        for f in bcfg["files"]:
            o, a = load_demo(ROOT / f)
            raw = np.memmap(ROOT / f, dtype=np.uint8, mode="r")
            n = len(a)
            st = raw[16 + 4 * n * P.OBS_DIM + n:16 + 4 * n * P.OBS_DIM + 2 * n].view("i1")
            m = np.isin(st, list(keep))
            obs_l.append(np.array(o[m]))
            act_l.append(np.array(a[m]).astype(np.int64))
        demos = (torch.from_numpy(np.concatenate(obs_l)), torch.from_numpy(np.concatenate(act_l)))
        demo_coef = float(bcfg.get("coef", 0.1))
        print(f"demonstrations: {len(demos[1])} samples, coef {demo_coef}", flush=True)

    steps = int(tr["steps_per_worker"])
    n_workers = int(tr["workers"])
    decision_frames = int(env.get("decision_frames", 2))
    gamma, lam = float(tr.get("gamma", 0.995)), float(tr.get("lambda", 0.95))
    pool = WorkerPool(n_workers, binary=ROOT / "build/rel/th08_worker", dat=(ROOT / env["dat"]).resolve(),
                      work_dir=run / "workers", weights_dir=(run / "weights").resolve(), capacity=2 * steps + 64,
                      seed=seed, difficulty=int(env.get("difficulty", 0)), shot=int(env.get("shot", 2)),
                      stage=int(env.get("stage", 0)), stages=int(env.get("stages", 1)),
                      decision_frames=decision_frames, max_frames=int(env.get("max_frames", 20000)),
                      rewinds=int(env.get("rewinds", 0)), snapshot_every=int(env.get("snapshot_every", 240)),
                      snapshots=int(env.get("snapshots", 3)),
                      danger_scale=float(env.get("danger_scale", 6.0)),
                      start_stages=env.get("start_stages", ()),
                      spell_damage_scale=float(env.get("spell_damage_scale", 1.0)),
                      shield=int(env.get("shield", 0)), anti_trap=bool(env.get("anti_trap", False)),
                      shield_margin=float(env.get("shield_margin", 0.0)))
    log_f = open(run / "log.csv", "w", newline="")
    log = None
    total_steps = 0
    budget = int(float(tr["total_steps"]))
    # Version 0 is the workers' uniform random policy, used before the first
    # update unless the run starts from a checkpoint.
    warm = bool(tr.get("init_checkpoint"))
    version = 0
    t_start = time.time()
    try:
        it = 0
        while total_steps < budget:
            it += 1
            if it > 1 or warm:
                version = it if warm else it - 1
                model.export(run / "weights" / f"policy-{version}.bin", version)
            t0 = time.time()
            streams = pool.collect(version, steps)
            t1 = time.time()
            batch = build_batch(streams, model, rw, gamma, lam, decision_frames)
            stats = ppo_update(model, opt, batch, ppo_cfg, rng, demos, demo_coef)
            t2 = time.time()
            n = len(batch.actions)
            total_steps += n
            frames = int(sum(s["frames"].sum() for s in streams))
            damage = float(sum(s["damage"].sum() for s in streams))
            row = {"iteration": it, "steps": total_steps, "weights": version, "batch": n,
                   "collect_s": round(t1 - t0, 2), "update_s": round(t2 - t1, 2),
                   "frames_per_s": round(frames / max(t1 - t0, 1e-9)), "elapsed_s": round(time.time() - t_start),
                   "value_mean": float(batch.values.mean()), "return_mean": float(batch.returns.mean()),
                   "explained_var": round(float(1 - np.var(batch.returns - batch.values)
                                                / max(np.var(batch.returns), 1e-8)), 4),
                   "damage_per_kframe": round(1000 * damage / max(frames, 1), 2),
                   "danger_mean": round(float(np.mean(np.concatenate([s["danger"] for s in streams]))), 4)}
            decisions = sum(int(np.sum(s["action"] >= 0)) for s in streams)
            row["contact_rate"] = round(sum(int(contact_mask(s, rw.contact_frames, rw.contact_clear_for).sum()) for s in streams
                                            if len(s)) / max(decisions, 1), 5)
            row |= episode_stats(streams)
            row |= {k: round(v, 5) if isinstance(v, float) else v for k, v in stats.items()}
            if log is None:
                keys = list(row) + [k for k in ("clear_rate", "miss_rate", "timeout_rate", "error_rate",
                                                "episode_frames_mean", "episode_frames_max") if k not in row]
                keys += [f"s{st}_{f}" for st in range(9) for f in ("eps", "clears", "frames")
                         if f"s{st}_{f}" not in keys]
                keys += [f"{k}{st}_{f}" for k in ("c", "p") for st in range(9) for f in ("eps", "clears")
                         if f"{k}{st}_{f}" not in keys]
                log = csv.DictWriter(log_f, fieldnames=keys, extrasaction="ignore")
                log.writeheader()
            log.writerow(row)
            log_f.flush()
            print(json.dumps(row), flush=True)
            if it % int(tr.get("checkpoint_every", 50)) == 0:
                torch.save({"model": model.state_dict(), "iteration": it, "steps": total_steps},
                           run / "checkpoints" / f"it{it:05d}.pt")
        torch.save({"model": model.state_dict(), "iteration": it, "steps": total_steps},
                   run / "checkpoints" / "final.pt")
        model.export(run / "weights" / "final.bin", it)
    finally:
        pool.close()
        log_f.close()


if __name__ == "__main__":
    main()
