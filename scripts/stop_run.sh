#!/bin/sh
# Stops a training run by its config file and waits until its trainer and
# workers are gone. Usage: scripts/stop_run.sh configs/<config>.toml
set -u
cfg=$1
pids=$(ps -eo pid=,args= | awk -v c="$cfg" '$2 ~ /python$/ && $3 == "-m" && $4 == "th08rl.train" && $5 == c {print $1}')
[ -z "$pids" ] && { echo "no trainer running $cfg"; exit 0; }
echo "stopping trainer $pids ($cfg)"
kill $pids
for i in $(seq 1 30); do
    alive=0
    for p in $pids; do kill -0 "$p" 2>/dev/null && alive=1; done
    [ $alive -eq 0 ] && { echo "stopped"; exit 0; }
    sleep 1
done
echo "trainer still alive after 30 s" >&2
exit 1
