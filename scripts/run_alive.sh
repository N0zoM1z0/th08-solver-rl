#!/bin/sh
# Exits 0 while a trainer runs the given config, 1 otherwise. Matches the
# trainer's exact command line (python -m th08rl.train <config>), never the
# calling shell, whose command line merely contains the pattern.
# Usage: scripts/run_alive.sh configs/<config>.toml
ps -eo args= | awk -v c="$1" '$1 ~ /python$/ && $2 == "-m" && $3 == "th08rl.train" && $4 == c {found=1} END {exit !found}'
