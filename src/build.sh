#!/bin/sh
set -eu
cd "$(dirname "$0")"
out=${OUT:-build}
mkdir -p "$out"
cc=${CC:-cc}
case "${1:-desktop}" in
 desktop)
  pkg-config --exists sdl2 || { echo "Install SDL2 development files and pkg-config"; exit 1; }
  "$cc" -O3 -std=c11 -Wall -Wextra $(pkg-config --cflags sdl2) main.c $(pkg-config --libs sdl2) -lm -o "$out/lumenwild"
  sh ./build.sh host
  ;;
 host)
  "$cc" -O3 -std=c11 -DHEADLESS main.c -lm -o "$out/islesd"
  "$cc" -O2 -std=c11 -Wall -Wextra tether.c -o "$out/tether"
  ;;
 tekko)
  zig=${ZIG:-zig}
  : "${SDL_HEADERS:?Set SDL_HEADERS to the directory containing SDL.h}"
  : "${TEKKO_SDK:?Set TEKKO_SDK to the directory containing libSDL2.so}"
  dest="$out/HOME/lumenwild"
  mkdir -p "$dest"
  armcc() {
    "$zig" cc -std=c11 -target arm-linux-gnueabihf.2.36 -mcpu=cortex_a7 -O3 -s "$@"
  }
  armcc -DTEKKO -I"$SDL_HEADERS" main.c "$TEKKO_SDK/libSDL2.so" -lm -o "$dest/lumenwild"
  armcc tether.c -o "$dest/tether"
  cp launch.sh "$dest/"
  cd "$dest"
  if command -v sha256sum >/dev/null; then sha256sum lumenwild tether launch.sh >SHA256SUMS
  else shasum -a 256 lumenwild tether launch.sh >SHA256SUMS
  fi
  ;;
 *) echo "sh build.sh [desktop|host|tekko]";exit 2;;
esac
