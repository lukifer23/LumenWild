#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export BW_ROOT="${BW_ROOT:-$(realpath ../Barellwing)}"
tools="$BW_ROOT/artifacts/tekko-tools/python"
out="$PWD/src/build/home3"
mkdir -p "$out"
cp "$BW_ROOT"/handheld/tekko/{art.py,home.c,launcher.sh,volume.h} "$out/"
patch -d "$out" -p1 < launcher/three-games.patch
cd "$out"
sh -n launcher.sh
PYTHONPATH="$tools" python3 art.py .
cc -Wall -Wextra -Werror -O2 -std=c11 -I/usr/include/SDL2 home.c -lSDL2 -lz -o verify-home
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software ./verify-home --verify
"$tools/ziglang/zig" cc -O2 -std=c11 -target arm-linux-gnueabihf.2.36 -mcpu=cortex_a7 \
  -I/usr/include/SDL2 home.c -L"${TEKKO_SDK:?}" -lSDL2 -lz -s -o home
