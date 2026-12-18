#!/bin/bash
# Build only. Never write into the installed emulator directory.
set -euo pipefail
src=$(realpath "${1:?supply a clean PPSSPP v1.20.4 checkout}")
libs=$(realpath "${2:?supply the Tekko sysroot usr/lib}")
out=$(realpath -m "${3:?supply a local output directory}")
here=$(dirname "$(realpath "$0")")
prefix=arm-none-linux-gnueabihf
[[ $(git -C "$src" rev-parse HEAD) == fa50bb1976065c4f8b1b47af227d367fe9771555 ]]
[[ $(git -C "$src/ffmpeg" rev-parse HEAD) == 1e3b4965632f60b1d85360261d1b9dd45444bc71 ]]
git -C "$src" diff --quiet --ignore-submodules -- || exit 1
git -C "$src" diff --cached --quiet || exit 1
patches=("$here/ppsspp-stable.patch")
case "${4:-stable}" in
    stable) ;;
    fast) patches+=("$here/ppsspp-fastpath.patch" "$here/ppsspp-drawsync.patch") ;;
    qa|trace|armload|vertex|pixels)
        patches+=("$here/ppsspp-fastpath.patch" "$here/ppsspp-drawsync.patch" "$here/ppsspp-test-output.patch")
        if [[ $4 != qa ]]; then patches+=("$here/ppsspp-render-trace.patch"); fi
        if [[ $4 == armload || $4 == vertex || $4 == pixels ]]; then patches+=("$here/ppsspp-arm-load.patch"); fi
        if [[ $4 == vertex || $4 == pixels ]]; then patches+=("$here/ppsspp-vertex-stream.patch"); fi
        if [[ $4 == pixels ]]; then patches+=("$here/ppsspp-pixels.patch"); fi
        ;;
    *) echo "expected stable, fast, qa, trace, armload, vertex or pixels" >&2; exit 2 ;;
esac
# Later patches extend earlier edits to libretro/link.T. Validate the
# complete sequence in a disposable index before touching the checkout.
(
    scratch=$(mktemp -d)
    trap 'rm -rf "$scratch"' EXIT
    export GIT_INDEX_FILE="$(realpath "$scratch")/index"
    git -C "$src" read-tree HEAD
    git -C "$src" apply --cached "${patches[@]}"
)
mkdir -p "$out/include"
for dir in EGL GLES2 GLES3 KHR X11; do
    cp -R "/usr/include/$dir" "$out/include/"
done
for lib in GLESv2 EGL z; do
    readelf -h "$libs/lib$lib.so" | grep -q 'Machine:.*ARM'
done
cd "$src/libretro"
if [[ ${4:-stable} == pixels ]]; then
    # Mesa's transitive dependencies resolve against the handheld's libc.
    "$prefix-gcc" -std=c11 -Wall -O2 -mcpu=cortex-a7 -I"$out/include" -L"$libs" \
        -Wl,--allow-shlib-undefined "$here/psp-alpha.c" -lEGL -lGLESv2 -o "$out/alpha"
fi
flags="-marm -mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -D__NEON_OPT -DARM_ASM -I$out/include -Wno-psabi"
# The generic armv7 platform string misses the Makefile.common ARM JIT list.
options=(platform=armv7-neon-hardfloat-gles TARGET_ARCH=arm
    FFMPEGLIBDIR=../ffmpeg/linux/armv7/lib FFMPEGINCFLAGS=-I../ffmpeg/linux/armv7/include
    AS="$prefix-gcc" CC="$prefix-gcc" CXX="$prefix-g++" LD="$prefix-g++" AR="$prefix-ar"
    CPUFLAGS="$flags" CPUOPTS="-O3 -DNDEBUG"
    GL_LIB="-L$libs -lGLESv2 -lEGL -lz -latomic -pthread")
decoder=../GPU/Common/VertexDecoderHandwritten.o
make -B "${options[@]}" "$decoder"
cp "$decoder" "$out/original.o"
git -C "$src" apply "${patches[@]}"
make -B -j"${JOBS:-8}" "${options[@]}" all
"$prefix-strip" -o "$out/ppsspp_libretro.so" ppsspp_libretro.so
sha256sum "$out/ppsspp_libretro.so"
# Give the unmodified decoder distinct symbol names for the guard-page test.
nm "$out/original.o" | awk '$2=="T" {print $3, "orig_" $3}' |
    sed -e '/_Z21VtxDec_Tu8_C5551_Ps16PK/s/ orig_.*/ original_gta/' \
        -e '/_Z24VtxDec_Tu16_C8888_PfloatPK/s/ orig_.*/ original_gow/' >"$out/names"
"$prefix-objcopy" --redefine-syms="$out/names" "$out/original.o" "$out/reference.o"
# Use the same include paths, defines and target ABI as the core.
make "${options[@]}" -f Makefile -f - CHECK_SRC="$here/psp-vertices.cpp" OUT="$out" check-vertices <<'MAKE'
check-vertices:
	$(CXX) $(CXXFLAGS) "$(CHECK_SRC)" "$(OUT)/reference.o" ../GPU/Common/VertexDecoderHandwritten.o ../GPU/GPUState.o ../Core/HDRemaster.o -Wl,--gc-sections -s -o "$(OUT)/vertices"
MAKE
