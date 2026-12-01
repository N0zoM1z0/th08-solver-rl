#!/usr/bin/env python3
"""Exports training checkpoints to the worker policy format at the current
observation version (older observations are expanded with zero weights, so
the policy computes what it did).

Usage: scripts/export_policy.py CHECKPOINT.pt OUT.bin [CHECKPOINT.pt OUT.bin ...]
"""
import sys
from pathlib import Path

import torch

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from th08rl import protocol as P  # noqa: E402
from th08rl.model import ActorCritic  # noqa: E402


def main():
    args = sys.argv[1:]
    if not args or len(args) % 2:
        sys.exit(__doc__)
    for ck, out in zip(args[::2], args[1::2]):
        state = torch.load(ck, map_location="cpu")["model"]
        hidden = state["pi.0.weight"].shape[0]
        layers = sum(1 for k in state if k.startswith("pi.") and k.endswith(".weight")) - 1
        model = ActorCritic(P.OBS_DIM, P.N_ACTIONS, hidden=hidden, layers=layers)
        expanded = model.load_expanding(state)
        Path(out).parent.mkdir(parents=True, exist_ok=True)
        model.export(Path(out), P.PROTO_VERSION)
        print(f"{ck} -> {out}{' (expanded)' if expanded else ''}")


if __name__ == "__main__":
    main()
