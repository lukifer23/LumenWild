# Lumenwild engineering notes

## Handheld controls in 5.4

SDL may list a binding for a button the player cannot physically press.
The Tekko controls use Select with L1 or R1 for the two stick-click actions.
A Select tap resolves on release. A shoulder press consumes that tap and
keeps the belt slot unchanged. The same gesture can zoom the atlas or
reset the camera, so the HUD shows the action for the current screen.
The [5.4 checks](VALIDATION.md#controls-54) separate SDL input coverage
from the pending test of physical button labels and comfort.

## Evidence and tradeoffs

* [Barrelwing hardware log, c5f8f9d](https://github.com/lukifer23/Barrelwing-The-Great-Sky-Heist/blob/c5f8f9d/docs/TEKKO_ONE.md) and [native launcher](https://github.com/lukifer23/Barrelwing-The-Great-Sky-Heist/blob/c5f8f9d/handheld/tekko/launcher.sh) describe the A23 Panel 2 development unit, goodluckOS 0.1.0, SDL2, the existing appctl handoff and a 640 by 480 panel measured near 55.13 Hz. The earlier 2D game timings are useful display context only. The [hardware log](VALIDATION.md#hardware-status) records goodluckOS 0.0.1 on the development console and a supervisor matching 0.1.0. See [the 1.7 device pass](VALIDATION.md#tekko-one) and [1.9 checks](VALIDATION.md#tekko-one-and-native-sync-19).
* [Release device tree](https://github.com/CodeZombie/goodluckOS/blob/0.1.0/kernel/dts/ga36mb.dtsi) declares 0x20000000 bytes of memory, or 512 MiB. Available memory varies. Record /proc/meminfo after launch. The [release gadget script](https://github.com/CodeZombie/goodluckOS/blob/0.1.0/rootfs/board/my-device/rootfs-overlay/etc/init.d/S30usb-gadget) selects ACM and MTP. The [newer upstream networking guide](https://github.com/CodeZombie/goodluckOS#usb-network) describes switching MTP off for networking. Its default addresses can overlap when connecting several devices. A serial bridge keeps separate device paths without modifying the OS. [GA36 port guide](https://ga36.genserek.net/help/) recommends USB-A or a hub and warns about direct C-to-C.
* [Luanti handheld port, af006e1](https://github.com/alvesmaicon/luanti/blob/af006e1/goodluckos/README.md) is the strongest evidence that a richer voxel game can run on this family. The author reports 20 FPS in a forest and 10–11 across water at 640 by 480. It provides a much deeper ecosystem. The handheld menu removes network entries and its distribution assumes an App Installer. A separate Luanti experiment makes sense if content breadth outweighs predictable resource use. Check licenses for the engine, game, mods and each asset separately before distributing any fork.
* [Craft](https://github.com/fogleman/Craft) illustrates a compact C renderer and a Python multiplayer server. Its desktop OpenGL path would require adaptation. This implementation uses original code, procedural art, glyphs, synthesized music and a bank of [credited CC0 sounds](src/AUDIO.md). The update includes no ROM, firmware, SDK or SDL shared object.

## Architecture

The 128 × 128 × 48 map holds 786,432 one-byte voxels. It has hard boundaries and no background chunk streaming. The renderer uses voxel grid traversal per ray, procedural 8 × 8 textures, face shading, nearby light sampling, atmosphere, water animation and depth-tested sprites. The default 160 × 120 view needs a quarter of the rays of 320 × 240. A 320 × 240 interface is scaled with nearest sampling. One SDL worker and the main thread claim groups of six rows, synchronizing before models and UI. SDL2 presents the result with an accelerated renderer if available. The terrain itself is CPU-rendered. The 30 Hz simulation is independent of presentation. Live play follows renderer sync or schedules frames against the display rate. A selectable half rate budgets about 36.3 ms on the reported panel. The 55.13 Hz and 60 Hz fallback values apply to Tekko and desktop respectively.

The host processes inputs, collision, 22 creatures, crop updates and team objectives. Joining transfers a run-length encoded world. Each tick carries bounded voxel deltas and compressed simulation state. Saves include a version marker and corruption checksum, use a temporary file with synchronization and rename, and rotate a backup. Binary layout is little-endian with a shared C ABI. All peers must match. Serial framing hex-encodes bytes and approximately doubles traffic. No packet prediction, authentication or bandwidth adaptation is implemented. A slow guest may see input lag or disconnect. Creature navigation is simple, water is static, the original glass was opaque (current builds use framed windows), and there are no infinite worlds, automation circuits, public matchmaking, PvP, user accounts, mod API or full commercial-game feature parity. The goals, game rules and art are original.

## Rebuilding

Work from src. The host build requires a C11 compiler and the desktop game also needs pkg-config and SDL2. The test client and dedicated server use the same simulation. Do not run integration tests against real saves.

```sh
sh build.sh host
python3 check.py
sh build.sh desktop
tempdir=$(mktemp -d)
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./build/lumenwild --verify "$tempdir/scenes"
cc -O2 -std=c11 $(pkg-config --cflags sdl2) playtest.c $(pkg-config --libs sdl2) -lm -o build/playtest
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./build/playtest "$tempdir/session"
```

For a Tekko rebuild use Zig 0.14.1 as in Barrelwing. Set ZIG to its executable, SDL_HEADERS to the directory containing the release SDL.h and TEKKO_SDK to your private directory containing a matching ARM hard-float libSDL2.so. Run `sh build.sh tekko`. The output is build/HOME/lumenwild. The shipped build linked against locally cross-compiled [SDL 2.32.10](https://github.com/libsdl-org/SDL/tree/release-2.32.10) with the same SONAME. The console supplies its installed library at runtime. Confirm ld-linux-armhf.so.3, libSDL2-2.0.so.0, libm.so.6 and libc.so.6. Use the private SDK to resolve any device-specific difference.

## Original 0.1 test record

For the current build, see [5.4 validation](VALIDATION.md#controls-54).

* Linux desktop and ARM under QEMU user mode passed deterministic generation, collision, block placement and recovery, crafting, shrine and beacon rules, journal unlocks, corrupted primary save fallback, plus three simulated day cycles per mode. The quest-rule tests supply materials and shrine coordinates directly. No end-to-end human playthrough has been performed.
* The shipped ARM executable under QEMU completed 180 presentations at each detail level using SDL 2.32.10 dummy video and software rendering. It exercised menu actions. The shots folder holds scripted framebuffer captures enlarged 2×. Some scenes force camera, time of day or victory state. Host one-thread and two-thread captures matched byte-for-byte. Address and undefined behavior sanitizers passed on the host simulation and capture paths, with leak detection disabled because this runtime blocks it. SDL button events exercised a desktop save and reopen session.
* A Linux host accepted three concurrent guest slots. One ran the ARM game binary under QEMU. Another traversed a virtual serial pair with the ARM helper under QEMU. All three consumed a plank and reported c563a062 → 534d7986 for the voxel map. Duplicate slot admission was rejected. An independent reopen after server restart read the modified map. This does not establish real USB throughput, reliability or player feel.
* Apple Silicon command-line host and serial programs cross-compiled. The macOS game translation unit compiled to an object. Mac linking against the local SDL, sound, controller mapping and real USB sessions still need a Mac. Build at the destination to use the local toolchain.

## Physical acceptance

1. Verify ABI, hashes, idle appctl status and free space. Launch verify twice, once per threading mode. Retain logs and check the hardware renderer, controller name, audio, colors, HUD margins and page changes. Record median, p95 and maximum times. Use a spare profile.
2. At low detail compare view distances 24 and 36 from camp, a high overlook, shore and a deep cave. Measure 10 minutes including autosave and monitor free memory, peak resident memory, audio interruptions, temperature and frame stalls. Aim for steady half refresh. Prefer the faster measured configuration. If compute-bound, profile terrain traversal and lights before introducing platform-specific code.
3. Try a fresh seed. Reach a shrine with ordinary controls, harvest a crop, craft a drill, mine sunstone, place a vault, recover from a fall and complete the beacon. Verify edits and equipment after a clean exit and a cold restart. Never use the primary save for forced-failure tests.
4. Host on Mac. First try one serial console, then two, then three. Verify simultaneous changes, shared vault transfer, a rally marker, respawn, disconnection, slot reuse, host restart and no changes to Barrelwing. Test input latency during a fresh join. Verify the original home returns.
5. Only after physical evidence supports it, evaluate direct OTG. Identify a working host port, a compatible peripheral transport, kernel drivers and stable power roles. If both machines already have routed IP use direct IPv4. Otherwise retain the Mac path. Do not experiment with forced host modes, improvised power cables or firmware updates on a working card.
