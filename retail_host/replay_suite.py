#!/usr/bin/env python3
"""Plays the reconstruction's replay corpus in the native host and compares
every stage-end score with the corpus manifest (config/replay-fixtures.json).

Each replay runs in its own staged game directory as replay slot No.01.
A replay passes when every recorded stage is played, in order, with exactly
the recorded end score, and playback ends on its own.

Usage: retail_host/replay_suite.py [--jobs N] [--only ID ...] [--out results.json]
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REF = ROOT / "_reference" / "th08"
GAME = ROOT / "_reference" / "game" / "th08"
HOST = ROOT / "build" / "retail_host" / "th08replay"
CORPUS = REF / "tests" / "fixtures" / "replays" / "th08-1.00d" / "accepted"
MIN_AVAILABLE_KB = 8 * 1024 * 1024  # never start a replay below 8 GiB available


def mem_available_kb():
    with open("/proc/meminfo") as f:
        for line in f:
            if line.startswith("MemAvailable:"):
                return int(line.split()[1])
    return 0


def run_one(fixture, work):
    d = work / fixture["id"]
    if d.exists():
        shutil.rmtree(d)
    (d / "replay").mkdir(parents=True)
    for name in ("th08.exe", "th08.dat", "thbgm.dat"):
        os.symlink(GAME / name, d / name)
    shutil.copy(CORPUS / fixture["file"], d / "replay" / "th8_01.rpy")
    while mem_available_kb() < MIN_AVAILABLE_KB:
        time.sleep(5)
    t0 = time.time()
    with open(d / "stderr.txt", "w") as err:
        p = subprocess.run([str(HOST), str(d)], stdout=subprocess.PIPE, stderr=err, timeout=3600, text=True)
    lines = [l for l in p.stdout.splitlines() if l.startswith("{")]
    result = json.loads(lines[-1]) if lines else {"end": f"exit-{p.returncode}", "stages": []}
    expected = [(s["index"], s["endScore"]) for s in fixture["stages"]]
    got = [(s["stage"], s["score"]) for s in result["stages"]]
    ok = got == expected and result["end"] in ("state-7", "title")
    shutil.rmtree(d)
    return {"id": fixture["id"], "file": fixture["file"], "ok": ok, "expected": expected, "got": got,
            "end": result["end"], "frames": result.get("frames"), "seconds": round(time.time() - t0, 1)}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=12)
    ap.add_argument("--only", nargs="*")
    ap.add_argument("--out", default=str(ROOT / "run" / "replay-suite.json"))
    args = ap.parse_args()
    fixtures = json.load(open(REF / "config" / "replay-fixtures.json"))["fixtures"]
    if args.only:
        fixtures = [f for f in fixtures if f["id"] in args.only or f["file"] in args.only]
    work = ROOT / "run" / "replay-suite"
    work.mkdir(parents=True, exist_ok=True)
    results = []
    with ThreadPoolExecutor(args.jobs) as pool:
        for r in pool.map(lambda f: run_one(f, work), fixtures):
            results.append(r)
            status = "ok  " if r["ok"] else "FAIL"
            print(f"{status} {r['id']:<28} {r['file']} end={r['end']} frames={r['frames']} {r['seconds']} s", flush=True)
            if not r["ok"]:
                print(f"     expected {r['expected']}\n     got      {r['got']}", flush=True)
    passed = sum(r["ok"] for r in results)
    frames = sum(r["frames"] or 0 for r in results)
    print(f"{passed}/{len(results)} replays match, {frames} frames")
    json.dump({"passed": passed, "total": len(results), "results": results}, open(args.out, "w"), indent=1)
    return 0 if passed == len(results) else 1


if __name__ == "__main__":
    sys.exit(main())
