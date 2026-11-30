#!/bin/sh
# Stages a game directory for the native host: links the read-only game files
# and gives the game a private place for the files it writes (th08.cfg,
# score.dat, log.txt, replays).
# Usage: retail_host/stage_game.sh <installation> <staged-dir> [score.dat]
set -eu
src=$(cd "$1" && pwd)
dst=$2
mkdir -p "$dst"
for f in th08.exe th08.dat thbgm.dat; do
    ln -sf "$src/$f" "$dst/$f"
done
if [ $# -ge 3 ]; then
    cp "$3" "$dst/score.dat"
fi
sha256sum "$dst/th08.exe"
