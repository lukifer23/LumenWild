#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export BW_ROOT="${BW_ROOT:-$(realpath ../Barellwing)}"
BW_ROOT=$(realpath "$BW_ROOT")
tools="$BW_ROOT/artifacts/tekko-tools/python"
out="${HOME_BUILD_OUT:-$PWD/src/build/home3}"
mkdir -p "$out"
# The patches target this revision. A sibling checkout can move independently.
base=378e4153e06e97a4c031e6277652214644b09373
if git -C "$BW_ROOT" cat-file -e "$base^{commit}" 2>/dev/null; then
  mkdir -p "$out/base"
  git -C "$BW_ROOT" archive "$base" handheld/tekko/{art.py,home.c,launcher.sh,volume.h} \
    public/assets/{ui/app-icon.png,fonts/PressStart2P.woff2,fonts/Silkscreen.woff2} |
    tar -x -C "$out/base"
  BW_ROOT=$(realpath "$out/base")
fi
# An exported source tree at the same revision works without Git history.
cp "$BW_ROOT"/handheld/tekko/{art.py,home.c,launcher.sh,volume.h} "$out/"
echo "47159647ee38a32bf55cd0d8e6c25048b51e10dadd02db94ec52ac11192a8685  $out/launcher.sh" | sha256sum -c -
patch --batch --fuzz=0 -d "$out" -p1 < launcher/three-games.patch
patch --batch --fuzz=0 -d "$out" -p1 < launcher/library.patch
cp launcher/{library.h,doom.h,glyphs.py,library-check.c,library.cfg} "$out/"
cd "$out"
sh -n launcher.sh
PYTHONPATH="$tools" python3 glyphs.py .
cc -Wall -Wextra -Werror -O2 -std=c11 -I/usr/include/SDL2 home.c -lSDL2 -lz -o verify-home
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software ./verify-home --verify
if [[ -n ${TEKKO_EXPECT_GAMES:-} ]]; then
  cc -Wall -Wextra -Werror -O2 -std=c11 -I/usr/include/SDL2 library-check.c -lSDL2 -lz -o check
  ./check "${TEKKO_TEST_ROMS:?Set an absolute path to the ROM directory}" "$TEKKO_EXPECT_GAMES"
fi
"${ZIG:-$tools/ziglang/zig}" cc -O2 -std=c11 -target arm-linux-gnueabihf.2.36 -mcpu=cortex_a7 \
  -I/usr/include/SDL2 home.c -L"${TEKKO_SDK:?}" -lSDL2 -lz -s -o home
