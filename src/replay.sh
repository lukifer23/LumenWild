#!/bin/sh
# Linux only. Run after --lifecycle. Supply the new profile directory second.
set -eu
cd "$(dirname "$0")"
from=$1
dest=$2
unset LW_OUTCOMES
mkdir "$dest"
if [ -f "$from/before-deadline.lw" ]; then
  cp "$from/before-deadline.lw" "$dest/isle7.lw"
  cp "$from/before-beacon.lw" "$dest/isle8.lw"
  export LW_OUTCOMES=1
fi
cp "$from"/isle[1-5].lw "$dest/"
"${CC:-cc}" -O2 -std=c11 -Wall -Wextra -fPIC -shared $(pkg-config --cflags sdl2) \
  replay.c $(pkg-config --libs sdl2) -pthread -o "$dest/input.so"
"${CC:-cc}" -O2 -std=c11 -DHEADLESS resumecheck.c -lm -o "$dest/check"
# Limit the input driver to the one child. No global keyboard or pad events.
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 85 env \
  LD_PRELOAD="$(realpath "$dest/input.so")" ./build/lumenwild --play "$dest"
"$dest/check" "$dest"
