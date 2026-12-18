#!/usr/bin/env bash
# Build locally only. No device writes.
set -euo pipefail
cd "$(dirname "$0")/.."
export BW_ROOT="${BW_ROOT:-$(realpath ../Barellwing)}"
export ZIG="${ZIG:-$BW_ROOT/artifacts/tekko-tools/python/ziglang/zig}"
export SDL_HEADERS="${SDL_HEADERS:-$PWD/src/build/SDL2-2.32.10/include}"
: "${TEKKO_SDK:?Set TEKKO_SDK to the private ARM SDL2 and zlib directory}"
export HOME_BUILD_OUT="$PWD/src/build/home3"
bash launcher/build.sh
cd src
export OUT=build/next
sh build.sh tekko
dest=$OUT/HOME/lumenwild
"$ZIG" cc -std=c11 -target arm-linux-gnueabihf.2.36 -mcpu=cortex_a7 -O3 -s -DTEKKO \
  -I"$SDL_HEADERS" playtest.c "$TEKKO_SDK/libSDL2.so" -lm -o "$dest/playtest"
cp build/home3/{home,launcher.sh,library.cfg} usb-session.sh "$dest/"
cd "$dest"
sed -i 's|/home/player/lumenwild|/home/player/lumenwild-v2|g' launch.sh
files=(lumenwild tether launch.sh home launcher.sh playtest usb-session.sh library.cfg)
sha256sum "${files[@]}" > SHA256SUMS
tar czf ../../../v2.tgz "${files[@]}" SHA256SUMS
cat SHA256SUMS
sha256sum -c SHA256SUMS
# The update archive mirrors the installed game folder. Only include
# the managed files above and the offline guides and their screenshots beside the folder.
python3 - "${files[@]}" SHA256SUMS <<'PY'
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import hashlib, os, re, sys, time
build = Path.cwd().parents[2]
version = re.search(r'^#define LUMENWILD_VERSION "([0-9.]+)"$',
                    (build.parent / 'game.h').read_text(), re.M)[1]
guide = build.parents[1] / 'launcher/TEKKO.md'
if guide.read_text().splitlines()[0] != f'# Lumenwild {version} for Tekko One':
    raise SystemExit('Update the Tekko guide to match the game version')
dest = build / f'Lumenwild-{version}-Tekko.zip'
temp = dest.with_suffix('.zip.new')
with ZipFile(temp, 'w', compression=ZIP_DEFLATED, compresslevel=9) as package:
    # Explicit modes and one UTC timestamp keep the ZIP independent
    # of the build directory, timezone, file timestamps and umask.
    epoch = int(os.environ.get("SOURCE_DATE_EPOCH", "315532800"))
    when = time.gmtime(max(315532800, epoch))[:6]
    def add(path, name, mode):
        entry = ZipInfo(name, date_time=when)
        entry.create_system = 3
        entry.external_attr = (0o100000 | mode) << 16
        package.writestr(entry, Path(path).read_bytes(),
                         compress_type=ZIP_DEFLATED, compresslevel=9)
    add(guide, 'TEKKO.md', 0o644)
    first = guide.with_name('FIRST-ISLAND.md')
    add(first, first.name, 0o644)
    for name in sorted(set(re.findall(r'!\[[^\]]*\]\((screens/[a-z0-9-]+\.png)\)', first.read_text()))):
        add(guide.parent / name, name, 0o644)
    for item in sys.argv[1:]:
        mode = 0o644 if item in ('SHA256SUMS', 'library.cfg') else 0o755
        add(item, 'lumenwild-v2/' + item, mode)
with ZipFile(temp, 'r') as package:
    if package.testzip() is not None:
        raise SystemExit('Archive verification failed')
    # Verify the bytes a player will extract against the shipped manifest.
    prefix = 'lumenwild-v2/'
    manifest = ''.join(hashlib.sha256(package.read(prefix + item)).hexdigest()
                       + '  ' + item + '\n' for item in sys.argv[1:-1])
    if package.read(prefix + 'SHA256SUMS') != manifest.encode():
        raise SystemExit('Packaged files do not match SHA256SUMS')
temp.replace(dest)
print(dest)
PY
