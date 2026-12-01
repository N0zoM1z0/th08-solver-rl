#!/usr/bin/env python3
"""Exports the route members listed in policies/members.toml to worker
policy files and prints the route_eval command that plays them.

Usage: scripts/export_bundle.py DIFFICULTY [--out DIR]
  DIFFICULTY: easy, normal or lunatic (a table in policies/members.toml)
  --out: default run/bundle/<difficulty>

Each table maps a route stage to one checkpoint or a list (an ensemble,
whose logits th08_play averages): "0" plays Stages 1-3 (and any stage
without its own member), "3" Stage 4A, "5" Stage 5, "6" Final A.
"""
import argparse
import subprocess
import sys
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("difficulty")
    ap.add_argument("--out")
    args = ap.parse_args()
    manifest = tomllib.loads((ROOT / "policies/members.toml").read_text())
    table = manifest[args.difficulty]
    out = Path(args.out) if args.out else ROOT / "run/bundle" / args.difficulty
    out.mkdir(parents=True, exist_ok=True)
    pairs, files = [], {}
    for stage, ckpts in table["members"].items():
        ckpts = [ckpts] if isinstance(ckpts, str) else ckpts
        files[stage] = []
        for ck in ckpts:
            dst = out / (Path(ck).stem + ".bin")
            pairs += [str(ROOT / "policies" / ck), str(dst)]
            files[stage].append(dst)
    subprocess.run([sys.executable, str(ROOT / "scripts/export_policy.py"), *pairs], check=True)
    default = files.pop("0")
    if len(default) != 1:
        sys.exit("stage 0 (the default policy) must be a single checkpoint")
    cmd = ["scripts/route_eval.py", str(default[0].relative_to(ROOT) if default[0].is_relative_to(ROOT) else default[0])]
    for stage, fs in sorted(files.items()):
        cmd.append(f"--member {stage}=" + ",".join(str(f.relative_to(ROOT) if f.is_relative_to(ROOT) else f) for f in fs))
    cmd += [f"--difficulty {table['difficulty']}", "--temperature 0.5", "--shield 3 --anti-trap --shield-margin 2",
            "--seeds A-B"]
    print(" ".join(cmd))


if __name__ == "__main__":
    main()
