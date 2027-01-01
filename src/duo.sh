#!/bin/sh
# Two complete programs play together on a real host: build, drop out
# without warning, return, then beat the Delver. Run from src after
# sh build.sh host. Uses port 36470.
set -eu
out=$1
mkdir "$out"
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
host=
trap 'kill $host 2>/dev/null || true' EXIT
# Starts a host in world $1, then plays scene $2 from both seats.
together() {
  ./build/islesd --server "$out/$1" 1701 0 >"$out/$1-host.log" 2>&1 &
  host=$!
  sleep .5
  ./build/duopad "$2" 1 "$out/$1-1" >"$out/$1-1.log" 2>&1 &
  first=$!
  rc=0
  ./build/duopad "$2" 2 "$out/$1-2" >"$out/$1-2.log" 2>&1 || rc=$?
  if [ "$2" = build ]; then
    sleep 1
    ./build/duopad back 2 "$out/$1-3" >"$out/$1-3.log" 2>&1 || rc=$?
  fi
  wait "$first" || rc=$?
  kill "$host"
  wait "$host" || rc=$?
  host=
  if [ "$rc" != 0 ]; then cat "$out/$1"*.log; exit 1; fi
}
./build/duopad seed "$out/hall" >/dev/null
together camp build
grep -q 'saw the other player come back' "$out/camp-1.log"
grep -q 'is back with the same pack and world' "$out/camp-3.log"
together hall deep
grep -q 'beat the Delver' "$out/hall-1.log"
grep -q 'beat the Delver' "$out/hall-2.log"
echo "PASS two programs build together, one drops out and returns with its pack, and both beat the Delver"
