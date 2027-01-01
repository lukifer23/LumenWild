#!/bin/sh
# Build QA-only libraries locally. Never install them into the system directory.
set -eu
core=${1:?pass the backed-up ppsspp_libretro.so}
out=${2:?pass a local build directory}
test "$(basename "$core")" = ppsspp_libretro.so
echo "5fad612248720eee572634de2eca86f1005763722062b2c03d49d06fa7be5cbc  $core" | sha256sum -c -
src=$(dirname "$0")
mkdir -p "$out"
# Keep compiler-rt memory and math symbols out of the frontend's symbol scope.
echo '{ global: drmModePageFlip; eglSwapBuffers; local: *; };' >"$out/meter.map"
echo '{ global: retro_set_environment; local: *; };' >"$out/clock.map"
build_probe() {
    "${ZIG:-zig}" cc -O2 -target arm-linux-gnueabihf.2.36 -mcpu=cortex_a7 -s -shared -fPIC "$@" -ldl
}
case "${3:-stock}" in
    stock) set -- ;;
    trace) set -- -DTEKKO_TRACE '-DPSP_METER_CORE="/tmp/kt54/ppsspp_libretro.so"' ;;
    *) echo 'expected stock or trace' >&2; exit 2 ;;
esac
build_probe "$@" "$src/psp-meter.c" "$src/psp-sample.c" -Wl,--version-script="$out/meter.map" -o "$out/lean.so"
build_probe "$src/psp-clock.c" -Wl,--no-as-needed "$core" -Wl,-rpath,/usr/lib/libretro \
    -Wl,--version-script="$out/clock.map" -o "$out/probe_libretro.so"
test "$(nm -D --defined-only "$out/lean.so" | awk '{print $3}' | sort)" = "$(printf 'drmModePageFlip\neglSwapBuffers')"
test "$(nm -D --defined-only "$out/probe_libretro.so" | awk '{print $3}')" = retro_set_environment
readelf -d "$out/probe_libretro.so" | grep -F 'Shared library: [ppsspp_libretro.so]'
