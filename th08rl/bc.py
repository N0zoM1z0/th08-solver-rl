"""Behaviour cloning of the actor from demonstrations (env/extract.cpp).

Usage: python -m th08rl.bc <out.pt> <demo.bin> ... [--val FILE] [--epochs N] [--threads N]

Trains ActorCritic.pi with cross-entropy on the recorded actions and saves a
checkpoint that `train.init_checkpoint` accepts (the critic stays at its
initialization; see `train.value_warmup`)."""
import argparse
import json
from pathlib import Path

import numpy as np
import torch

from . import protocol as P
from .model import ActorCritic


def load(path: Path):
    raw = np.memmap(path, dtype=np.uint8, mode="r")
    magic, version, n, dim = np.frombuffer(raw[:16], "<u4")
    if magic != 0x44383054 or version != 1 or dim != P.OBS_DIM:
        raise ValueError(f"{path}: not a version 1 demo file for obs_dim {P.OBS_DIM}")
    n, dim = int(n), int(dim)
    obs = raw[16:16 + 4 * n * dim].view("<f4").reshape(n, dim)
    act = raw[16 + 4 * n * dim:16 + 4 * n * dim + n].view("u1")
    return obs, act


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("demos", nargs="+")
    ap.add_argument("--val", help="demo file held out for validation")
    ap.add_argument("--epochs", type=int, default=6)
    ap.add_argument("--batch", type=int, default=4096)
    ap.add_argument("--lr", type=float, default=1e-3)
    ap.add_argument("--threads", type=int, default=2)
    ap.add_argument("--hidden", type=int, default=256)
    ap.add_argument("--layers", type=int, default=2)
    args = ap.parse_args()
    torch.set_num_threads(args.threads)
    torch.manual_seed(0)
    parts = [load(Path(p)) for p in args.demos if p != args.val]
    obs = torch.from_numpy(np.concatenate([o for o, _ in parts]))
    act = torch.from_numpy(np.concatenate([a for _, a in parts]).astype(np.int64))
    val = load(Path(args.val)) if args.val else None
    if val:
        vobs, vact = torch.from_numpy(np.array(val[0])), torch.from_numpy(val[1].astype(np.int64))
    model = ActorCritic(P.OBS_DIM, P.N_ACTIONS, hidden=args.hidden, layers=args.layers)
    opt = torch.optim.Adam(model.pi.parameters(), lr=args.lr)
    rng = np.random.default_rng(0)
    n = len(act)
    print(json.dumps({"samples": n, "val_samples": int(len(vact)) if val else 0}), flush=True)
    for epoch in range(args.epochs):
        perm = torch.from_numpy(rng.permutation(n))
        total = correct = 0.0
        model.train()
        for start in range(0, n, args.batch):
            mb = perm[start:start + args.batch]
            logits = model.pi(obs[mb])
            loss = torch.nn.functional.cross_entropy(logits, act[mb])
            opt.zero_grad()
            loss.backward()
            opt.step()
            total += loss.item() * len(mb)
            correct += (logits.argmax(1) == act[mb]).sum().item()
        row = {"epoch": epoch + 1, "loss": round(total / n, 4), "acc": round(correct / n, 4)}
        if val:
            with torch.no_grad():
                vl = model.pi(vobs)
                row["val_loss"] = round(torch.nn.functional.cross_entropy(vl, vact).item(), 4)
                row["val_acc"] = round((vl.argmax(1) == vact).float().mean().item(), 4)
        print(json.dumps(row), flush=True)
    torch.save({"model": model.state_dict(), "bc": vars(args)}, args.out)


if __name__ == "__main__":
    main()
