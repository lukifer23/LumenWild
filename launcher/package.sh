#!/usr/bin/env bash
# Build locally only. No device writes.
set -euo pipefail
cd "$(dirname "$0")/.."
export BW_ROOT="${BW_ROOT:-$(realpath ../Barellwing)}"
export ZIG="${ZIG:-$BW_ROOT/artifacts/tekko-tools/python/ziglang/zig}"
export SDL_HEADERS="${SDL_HEADERS:-$PWD/src/build/SDL2-2.32.10/include}"
: "${TEKKO_SDK:?Set TEKKO_SDK to the private ARM SDL2 and zlib directory}"
echo "47159647ee38a32bf55cd0d8e6c25048b51e10dadd02db94ec52ac11192a8685  $BW_ROOT/handheld/tekko/launcher.sh" | sha256sum -c -
bash launcher/build.sh
cd src
export OUT=build/next
sh build.sh tekko
dest=$OUT/HOME/lumenwild
"$ZIG" cc -std=c11 -target arm-linux-gnueabihf.2.36 -mcpu=cortex_a7 -O3 -s -DTEKKO \
  -I"$SDL_HEADERS" playtest.c "$TEKKO_SDK/libSDL2.so" -lm -o "$dest/playtest"
cp build/home3/{home,launcher.sh} usb-session.sh "$dest/"
cd "$dest"
sed -i 's|/home/player/lumenwild|/home/player/lumenwild-v2|g' launch.sh
files=(lumenwild tether launch.sh home launcher.sh playtest usb-session.sh)
sha256sum "${files[@]}" > SHA256SUMS
tar czf ../../../v2.tgz "${files[@]}" SHA256SUMS
cat SHA256SUMS
