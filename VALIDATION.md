# Lumenwild development record

## 2026-12-11 · local baseline

The supplied ZIP SHA-256 was
`ab2b004303777ce54898fbc0ef5369b6910338770f8e4e42a3d67e92f602d12b`.
The initial import is `e2712a8`. The archive, supplied HOME package, screenshots,
SDK and build outputs stay outside Git. The source launch script matched the package.
The reference checkout was inspected read-only at `abc6afa` on feat/tekko-linux-native.
Its launcher, saves and native directory are reserved for Barrelwing.

Host tests ran on x86-64 Linux with GCC 16.2.1, Python 3.14.10 and sdl2-compat
2.32.74. The requested M3 Pro, macOS runtime and Mac USB setup remain untested.
Run `cd src && sh test.sh` with TCP 36470 and 36471 available. It uses
disposable directories and one pseudo-terminal. The desktop binary is
`src/build/lumenwild`. Start it from the project root with
`./src/build/lumenwild --play "$PWD/saves"`.

### ARM reproduction

All three original manifest entries passed. Both executables use ARM EABI5
hard float and /lib/ld-linux-armhf.so.3. The original game needs libSDL2-2.0.so.0,
libm.so.6 and libc.so.6. The helper needs libc.so.6. Zig 0.14.1 targeted
arm-linux-gnueabihf.2.36 and cortex_a7 at -O3. The original source object
linked against a local ARM build of SDL 2.32.10 exactly reproduced the game
(`30f3e845207f27864547356a6ae1605996b62a571c06683ac218bae86540585d`).
Tether matched (`a82e45adae2445dc5ff66247dcc9d4bcb9b81d53f15a67c330e5482466b714eb`).
Linking that same object to the private SDK changed the game binary to
`f77377f2ebcd1e2f49f4e20aace85c0c29f621e96c55fa2105c8c01fe8e0cc85`.
Use the private SDK for current handheld builds. Never install either library.

### Findings and regressions

- The server rotated saves before detecting a port conflict. It now binds first.
  A separate advisory lock protects each slot across file renames. Other
  clients using the original release do not observe that lock. Leave lock files
  in place while playing. Corruption recovery and startup refusal both passed.
- The renderer indexed sprite art by unchecked creature kind. Invalid kinds
  and nonfinite angles now fail state validation.
- On the last Dusk Rush tick, actions could still run after loss. The
  deadline now stops the simulation immediately. A harvest now waits for
  room for all three fruit and the seed.
- Glass now has open sight lines with solid frames and remains selectable.
  The title reuses a cached 320×240 image (300 KiB) while its view is unchanged.
- Three local guests including one over both serial programs and a PTY
  agreed on voxel digest c563a062 → 534d7986. All three distinct full
  inventory digests and the edited map matched after server restart.
  Duplicate guest admission was refused. Physical serial throughput is unknown.
- SDL events passed save, leave and reopen. Four modes each ran three day
  cycles. All 14 BMPs matched between one and two threads. GCC AddressSanitizer
  and UndefinedBehaviorSanitizer passed simulation and capture runs.

### Linux desktop measurements

Wayland, OpenGL, two terrain threads, 160×120 terrain. PipeWire opened.
The verification route rotates at each position for 60 measured frames after
three warmups. Times are between presentation returns including driver waits.
The diagnostic omits normal gameplay throttling. RSS is process high-water
memory. Seed 1701 generation took 1.215 ms. Peak RSS was 120780 KiB.
These measurements apply only to this Linux desktop session.

| Scene | 24 blocks median / p95 ms | 36 blocks median / p95 ms | 36 blocks mean paint ms |
|---|---:|---:|---:|
| Camp | 6.968 / 13.894 | 6.935 / 7.203 | 0.645 |
| Water | 6.971 / 7.197 | 6.928 / 7.388 | 0.487 |
| Mountain | 6.977 / 7.215 | 6.942 / 7.227 | 1.084 |
| Cave | 6.960 / 7.234 | 6.927 / 7.221 | 0.429 |
| Night | 6.928 / 7.221 | 6.945 / 7.250 | 0.645 |

### Hardware status

On December 11 the Linux host connected to one GA36-MB A23 over USB CDC ACM.
The panel reported 640×480. The device reported goodluckOS 0.0.1 and Linux
7.2.9-dirty armv7l. Its appctl SHA-256 matched the 0.1.0 release exactly
(`8b32ebc9ef6d90a196bd92d31dda17ed72e5d0444974141e9a35f76e22d04a51`).
The device clock was behind the host. All timings use elapsed time.
Preflight showed 506092 KiB RAM, 451036 KiB available, 497032 KiB free on
/home/player and 65184 KiB free in /tmp. The owner confirmed idle home.

The first serial transfer failed because timeout was absent. Its temporary
files were empty. A shell reader received the retry and the compressed archive
matched the host hash before extraction. Installed only in the new
`/home/player/lumenwild` directory. The ARM loader resolved SDL2 2.32.10,
libm and libc. All manifest entries matched on device. The game SHA-256 was
`fd79519771980a329a117eb29ace84a5612e34d0e756bad2872401c9c78dfe67`.
A verified local copy is in `src/build/known-good-404b703/lumenwild`.

The [release device tree](https://github.com/CodeZombie/goodluckOS/blob/0.1.0/kernel/dts/ga36mb.dtsi#L278-L285)
declares OTG and ID detection. The [startup script](https://github.com/CodeZombie/goodluckOS/blob/0.1.0/rootfs/board/my-device/rootfs-overlay/etc/init.d/S30usb-gadget)
configures a peripheral. The declaration alone does not verify the actual board wiring, power role,
host enumeration or a transport between consoles. Keep the USB mode unchanged.
The [supervisor](https://github.com/CodeZombie/goodluckOS/blob/0.1.0/rootfs/board/my-device/rootfs-overlay/usr/local/bin/appctl#L334-L345)
only prints populated groups. Confirm the launcher and absence of an active
application, plus actual idle home, before each request.

### Tekko rendering and launch

The supervisor launched verify and single as player and returned to the
launcher after each. Both reported KMSDRM, OpenGL ES 2, ALSA open and
GA36-MB Gamepad. Menu crafting, equip and back passed in both. All 14
BMP hashes matched between runs. [Scene timings](measurements/tekko-2026-12-11.csv)
cover 60 measured frames per view and range, using seed 1701 at low detail.
World generation took 24.6–24.8 ms. Peak route RSS was 17736 KiB.

| Terrain threads | Detail | 180 frames (ms) | Median (ms) | p95 (ms) | Peak (ms) |
|---|---|---:|---:|---:|---:|
| 2 | Low | 3283 | 18 | 19 | 36 |
| 2 | High | 6390 | 35 | 45 | 63 |
| 1 | Low | 3437 | 18 | 23 | 25 |
| 1 | High | 11411 | 62 | 80 | 86 |

Keep two terrain threads, low detail and 36 blocks by default. Mountain
p95 at 36 blocks fell from 32.012 to 19.948 ms with two threads. The
24-block setting reduced that to 18.318 ms. Measurements include display
waiting and exclude live multiplayer.

Play launched as player with /home/player/.local/lumenwild as the save
path. Sampled RSS was 18072 KiB. Logged out of serial with play running.
Physical button labels, sticks, triggers, audible output, gameplay exit,
cold save reload and physical co-op still need testing.

## 2026-12-11 · three-game home and workshop

The installed home now has Barrelwing, Super Mario Advance 2 and LumenWild.
The separate menu build reads the reference tree and applies a patch to copies
under src/build. The original menu and ROMs remain in place. Seven screens,
selection codes, volume indicator and power confirmation passed on Linux
and on the Tekko. The supervisor returned to the new home after testing.
Physical launch of all three entries via the D-pad still needs confirmation.

Set TEKKO_SDK to the private ARM library folder and run
`bash launcher/package.sh` from this repository. BW_ROOT defaults to the
adjacent Barellwing checkout. The output archive is src/build/v2.tgz.
The installed directory is /home/player/lumenwild-v2. The first standalone
build remains in /home/player/lumenwild. The installed game digest is
`bf4de44761a995295fbce74d1a6e933388e21a0074a6e55c008d8a966c15407a`.

For rollback, at idle home first compare the live .local/launcher.sh digest
to `a60b08c3b4f4a90545fa7b7413aa6a3e3d0e49c98b1e368f65de8b96c3b0c87e`.
A later update may own this file. The preserved lumenwild-v2/previous.sh
has digest `47159647ee38a32bf55cd0d8e6c25048b51e10dadd02db94ec52ac11192a8685`.
Copy that verified backup to an unused sibling file, check its hash and
rename it onto .local/launcher.sh. The change applies at next home entry.

### Hardware evidence

- [Two-thread route](measurements/tekko-v2.csv) before the camera update
  had a 19 ms worst p95 rounded to whole milliseconds. Live play no longer
  waits an extra 28 ms between presents. In the camera build the scripted
  run had 56 presents in 1009–1016 ms during three first-person windows
  and 56 in 1014 ms during one third-person window. These are short samples.
- The first SDL event script missed early buttons on hardware. It now waits
  for the input gate to open. The script placed a plank, switched the view,
  saved, resumed, checked the plank count and rally marker, and exited.
  The deterministic construction test placed three planks and two lanterns,
  crafted and placed a vault using one supplied copper, stored seven planks,
  reopened the world and retrieved the stack. The test deliberately damaged
  disposable saves to verify both backup detection and unreadable-slot handling.
- [Device captures](measurements/tekko-camera.png) show the same counter
  in both views before adding workshop supplies. The target matched, player
  position stayed unchanged and a close wall forced first person.
- The speaker and DAC switches were on. Headphone volume was 68% and DAC
  was 71%. The new mixer delivered 64257 nonzero samples with peak 25222
  in the scripted run. ALSA reported RUNNING and advancing hardware pointers.
  Software readings alone cannot establish audible sound.
- The empty ninth slot received a Haven workshop built on this Tekko.
  It includes extra building supplies. Its initial digest after readback was
  `3a507fe5cabd111e5567471c89869c031693e761f717604520898cbb28166db3`.
  For a separate reproduction use `lumenwild --workshop NEW_DIRECTORY`.
  The generated isle2.lw is the stocked file. Never overwrite existing slots.

### Wired multiplayer

One physical Tekko ran an ARM probe over USB CDC with two local guests
on a Linux server. All three saw three guests, placed one plank apiece
and changed the world digest from c563a062 to 534d7986. After restarting
the server, that digest and inventories 89d8dba8, 343f13b9 and e818110a
matched. The first attempt failed because lo was down. The new
`sh /home/player/lumenwild-v2/usb-session.sh` wrapper temporarily brings
up an unconfigured loopback and restores it on exit. Use it in place of
the plain device tether in the README. An initial reconnect leaked a late
frame into the serial shell. After adding a close acknowledgement and drain,
both connections ended cleanly and loopback was down and unaddressed.
No USB role, network service or persistent network configuration changed.
This tests protocol clients. Sustained interactive co-op, a second physical
handheld, direct OTG and macOS still need validation.

## 2026-12-11 · construction patterns

The owner confirmed audible sound from the camera build. The next installed
game SHA-256 is `d21fe5228bae55b62d0f4e685704276aa273b5bbf8a644180e58c9bd308fcd74`.
The previous binaries and manifest are in the device's lumenwild-v2/pre-wall
directory. The ninth slot's digest was unchanged after testing.

- Scripted SDL input on the Tekko selected Wall from pause, placed six
  planks, changed cameras, saved, left and resumed. All six coordinates
  contained planks and ten of the initial sixteen remained in inventory.
  The [three device captures](measurements/building.png) show an available
  wall, the rejected five-plank case and the reloaded wall. The two previews
  used a fresh world with controlled supply counts. Live first-person
  windows recorded 56 presents per 1015–1016 ms.
- The physical USB probe as guest 2 placed a wall with two Linux guests
  adding one plank each. All three reported world f2a33ae2 after the edits
  and on restart. Inventories were 89d8dba8, cfdc63fc and e818110a.
  The serial bridge closed cleanly and loopback returned to its prior state.
- The host suite and headless address and undefined-behavior sanitizer run
  passed. Tests cover rejection on a player, occupied cell or insufficient
  stock, merged inputs, a nine-cell floor, batch limits and a grazer choosing
  the player holding berries over a closer guest. The controller script uses
  injected SDL events. Hardware button labels and a second Tekko remain open.
- Final Tekko verification returned to home with 14 captures and passed
  the menu checks. Low detail took 3284 ms for 180 presents, with median
  18 ms and p95 19 ms. High detail took 6447 ms, median 35 ms and p95 45 ms.

## 2026-12-11 · gameplay audio and movement

The earlier owner report confirmed title audio only. The old world loop
played one 190 ms note every two seconds. Its eight-tick impact check could
miss a seven-tick mining action. The new build starts an impact immediately
and runs an independent 16-bar score on the audio clock. It adds separate
music and effects levels, jointed explorers and nearby grazers, a moving
first-person hand, material feedback, and progressive block fractures.
The installed game digest is
`b811cab35eaf5763c96a9b02eeb840d8bce5e6e478e79730d0f3bc00229304ba`.
The prior game, playtest and manifest are under lumenwild-v2/pre-score.

[Watch the Tekko recording](measurements/tekko-build-mine.mp4). The test
executable uses the game loop with scripted SDL controller, keyboard and
mouse events. It waited for actual changes before releasing dig. It used
a temporary world. Slot 9 retained its previous digest.

| Action | Device tick | Center cell | Planks |
| --- | ---: | --- | ---: |
| Build 3 × 2 wall | 1157 | Plank | 10 |
| Hold dig on lower center | 1208 | Air | 11 |
| Place one replacement | 1240 | Plank | 10 |

After changing camera, strafing and jumping, the script saved, left and
resumed. All six wall coordinates and the final inventory passed. The
Tekko recorded two placement cues, one strike and one break. During play,
202511 music samples and 41806 effect samples exceeded 100 in magnitude.
The recording pairs the device framebuffer at 15 FPS with the 22050 Hz mono
mixer signal. Both raw files matched their device SHA-256 values. The clip
does not measure speaker loudness or physical button mapping. The standalone
[score](measurements/lantern-paths.mp3) was rendered on the host through the
same mixer. Both arrangements and mute passed scoretest.

Low detail took 3283 ms for 180 frames, median 18 ms, p95 19 ms. High detail
took 7093 ms, median 38 ms, p95 49 ms. The previous high-detail run took
6447 ms. Further profiling is needed at high detail. The host integration
suite, both renderer modes, and address and undefined-behavior sanitizer
playtest passed.

To capture a new clip, set LW_CAPTURE=1 when running playtest with a new
directory. Reserve 30 MiB for the test. Convert the resulting files with

```sh
ffmpeg -f rawvideo -pix_fmt rgb565le -s 320x240 -r 15 -i view.raw \
  -f s16le -ar 22050 -ac 1 -i mix.raw -vf scale=960:720:flags=neighbor \
  -pix_fmt yuv420p -c:v libx264 -crf 15 -c:a aac -b:a 112k -movflags +faststart gameplay.mp4
```

## 2026-12-11 · 0.2 cabin and material sounds

The installed ARM executable has SHA-256
`c092dc0f776e8e8d0d49f9c975db0c91865e044d3dbb39339ec306e1fc4772bb`.
All seven deployed files passed the manifest check. The preceding binaries
and manifest are in /home/player/lumenwild-v2/pre-foley on the Tekko.

Run `src/build/lumenwild --cabin NEW_DIRECTORY` to repeat the route. The
directory must be new. The test starts Haven seed 11790 in slot 8 with
the normal starter pack. Scripted movement, aiming, jump, dig, use, equip,
craft, deposit and withdrawal go through the simulation tick. It uses
known coordinates and bypasses menu navigation. It does not inject
inventory or alter the map directly. It harvested eight logs, mined
one copper and three stone, crafted 40 planks, four cut stone and a vault,
then constructed a 5×5 shelter with a grass floor, open doorway, two
window openings, roof, three lights and storage. After a world checksum
comparison on reload, the player walked back inside and retrieved the
berries. The saved state remains outside with berries deposited.

Desktop and Tekko both finished at tick 2409. Both BMP files and the
save matched between machines. The save SHA-256 was
`b20b93f29c6c29ba41dab8893dbb8d312b62200ecd37f1b86a4a66dfe20a749b`.
It was copied to vacant slot 8 and verified. Slot 9 retained its checksum.
The [replay](measurements/cabin-replay.mp4) uses desktop simulation frames
at double speed with an observer camera, two short holds and music added
from scoretest.

The separate [Tekko SDL test](measurements/tekko-foley.mp4) placed six
planks, mined one and replaced it, leaving 10. Camera, vault, saved
inventory, reopen and fallback assertions passed. Both raw captures
matched their device hashes. Gameplay music peaked at 14878, effects at
15338 and output at 20389. The device reported ALSA playback active.
The recording cannot establish physical speaker quality or confirm hand
operation of every button. Low detail took 3265 ms for 180 presents
(median 18 ms, p95 19 ms). High took 7118 ms (median 38 ms, p95 48 ms).

The full host suite passed including 123 distinct clips, 50 shuffles of
each of 27 groups, 32 bars each of day and night scoring, three simulated
peers, restart inventory checks and identical images in both render modes.

## 2026-12-11 · 0.3 Lodge

The Tekko executable SHA-256 is
`87e96ddd02696c416c743d092db4ada2b8d05e1c1b9561818d882aabb7ab0a73`.
The previous game, playtest and manifest are in pre-lodge under the
development install. Back up saves separately before rolling back.

The desktop and Tekko ran the same scripted Creative route through
`--lodge NEW_DIRECTORY`. Movement, construction, mining the temporary
supports, stair ascent, saving, reloading, entering and using the shelf all
went through player commands. The test opens the door from outside. A
separate desktop test loaded the original 0.2 Haven save, recovered the
vault contents, installed a door from inside, opened it and walked out.
The original file stayed unchanged. The Creative slot 7 save and both
screenshots matched across platforms. Slot 7 SHA-256 was
`a5538b5790577988ec87d220ac108924282bfea8a018814ff454e8affc8c3907`.
Installing it preserved the existing hashes for slots 8 and 9.

The full desktop suite passed, including rejected placements, door
occupancy and mining, trading, crop growth, three guests with restart,
live SDL controls and 14 matching renderer captures. Address and undefined
behavior sanitizers passed the desktop simulation, lodge and cabin routes.
The Tekko SDL wall test passed with 46 sounds and 117 particles. Gameplay
score and effects peaked at 17333 and 13778 respectively.

Tekko low detail took 3265 ms for 180 presents, median 18 ms and p95
19 ms. High detail took 7036 ms, median 38 ms and p95 49 ms. The USB
guest and two desktop guests saw the same eight edits, including a wall.
After the server restarted, all three reported the same world checksum
and each inventory matched its own pre-restart checksum. The bridge closed
cleanly and restored loopback. This used one physical handheld.

## 2026-12-11 · 0.4 Village harvest

The development Tekko ran the ARM binary with SHA-256
`e7a1cc38bb8767674a075c015e0a6b9e8542251b830d1227b4e76c97ffaa6cf0`.
All seven manifest entries verified. The previous game, tether, playtest
and manifest are under pre-village in the development install.

### Gameplay and saves

Run `src/build/lumenwild --village NEW_DIRECTORY` with a new directory.
The scripted Haven player walks from camp to the eastern plots, plants a
seed in irrigated soil, waits for bloom and fruit, harvests, lights the
outdoor oven, saves mid-bake and reloads. Two batches make four pies.
The player trades three for two copper, walks to the overlook and saves
again. Both runs use ordinary player commands, including bounded aim and
movement. There are no inventory grants or direct map edits on the route.
The desktop and Tekko produced identical hashes for both saves and all
four gameplay captures. The resulting slot 6 hash is
`bf1e15f5cdfdad0aa748b6ab3542d2d578bcedd31f0a271932a998368a807f39`.
The device hashes for slots 7, 8 and 9 were unchanged.

Existing desktop 0.2 and 0.3 saves loaded successfully. The 0.2 test
entered the cabin and withdrew its berries. The 0.3 test checked both
door halves. Neither source save was rewritten. The full desktop suite
passed. Address and undefined behavior sanitizers passed the simulation
and all three building and farming routes. The handheld passed the
four-mode simulation, storm, cloak, trade and oven checks plus the live
SDL event test for editing, cameras, audio and inventory. SDL events were
injected programmatically. Physical button presses were not measured.

### Rendering

The two desktop render modes matched on 18 captures. The Tekko and desktop
also matched on storm, snow, mist and field guide captures. Those four
shots use selected camera positions and times in the renderer verifier.
The [gallery](measurements/villages.png) includes three of them alongside
three gameplay captures.

| Tekko test, 180 presents | Total | Median | p95 | Peak |
| --- | ---: | ---: | ---: | ---: |
| Low detail | 3265 ms | 18 ms | 19 ms | 22 ms |
| High detail | 7126 ms | 39 ms | 48 ms | 74 ms |

Low-detail median and p95 matched 0.3. High-detail median rose 1 ms and
p95 fell 1 ms in this run. Peak high-detail time rose from 52 to 74 ms.
These are single runs. The ten-scene route peaked at 17,740 KiB RSS.

### Multiplayer

The host suite uses two concurrent serial pseudo-terminal pairs plus
one direct TCP guest. Each bridge connects to the game server on 36470.
LW_TETHER_PORT selects the guest-side loopback port, default 36471.
The second local endpoint uses 36472. Restart uses the same transports.

The separate hardware run had one Tekko over USB, one desktop guest over
a serial pseudo-terminal and one direct desktop guest. All three saw the
same eight edits. After the server restarted, the world checksum was
`fd568bab` for every guest. Individual inventory checksums survived
reconnection. Both serial links closed cleanly and the handheld loopback
configuration was restored. A second physical Tekko was unavailable.

## 2026-12-11 · 0.4.1 World copies

The development Tekko ran ARM build
`3cbafa66f310d3ff1ae960796c5bba56feb89f9123b0030dba540ddec8f58ff7`.
All seven installed manifest entries verified. The prior game, test executable
and manifest are in pre-world-copy. Slots 6 through 9 matched their
pre-installation SHA-256 checksums after testing and relaunch.

The desktop suite and the supervised handheld playtest used disposable
profiles. The controller path copied the fallback of a deliberately damaged
primary to slot 3, then the new primary to slot 4. Changing slot 4's vault
and saving left the original recovery snapshot intact. The handheld slot 4
backup matched slot 3 byte for byte. The tests also covered cancellation,
a stale preview checksum, a held destination lock and occupied slots.
The copy screen BMP matched between desktop and Tekko.

Desktop passed three-guest restart, cabin, lodge, village and 18 matching
single and dual thread captures. Both platforms passed wall placement,
mining and rebuilding, camera fallback, crafting, storage and reload.
The device used KMSDRM, OpenGL ES 2 and ALSA. The playtest counted
47 sounds and 117 particles. The test inputs were scripted.

| Tekko test, 180 presents | Total | Median | p95 | Peak |
| --- | ---: | ---: | ---: | ---: |
| Low detail | 3265 ms | 18 ms | 19 ms | 22 ms |
| High detail | 7223 ms | 39 ms | 50 ms | 80 ms |

High detail still spikes. Its median matched the previous run, while
p95 rose 2 ms and peak rose 6 ms. These are single runs.

## 0.5 Market day

The development Tekko ran ARM SHA-256
`f87e2639b99c903c89667c533d1133502f3dfc237ac1a67c1f88be3c909f7255`.
All seven install checks passed. The replaced files are in pre-market.
The original four save files remained byte-identical during testing.

### Coverage

- Desktop and Tekko passed the market routine, rejected deliveries into
  full packs, duplicate submissions, shared project progression across
  players, village-specific rewards, save and reload. These are simulation
  tests. The separate village route still exercises planting and barter.
- The Creative crossing uses player movement, aimed placement, inspection
  and direct use through normal simulation ticks. The player builds a
  gateway, bridge, clock and music box, saves with the box playing, reloads,
  switches it off and crosses the raised deck. Crossing and request screen
  captures matched across architectures.
- Desktop address and undefined behavior sanitizers passed the simulation
  and crossing. A separate run migrated a copy of the 0.4 village save,
  checked the pie and copper, saved in 0.5 and reopened with the same
  terrain checksum. The new eight-byte state extension is zeroed on import.
- The supervised handheld test ran on KMSDRM, GLES2 and ALSA. Scripted
  input built, mined and replaced a wall. It also verified camera fallback,
  inventory, world copying and corruption recovery. The test counted
  51 sounds and 117 particles. The desktop score test rendered 64 beats
  per arrangement as well as the day and night cycles.
- One Tekko via USB, a desktop guest via a serial pseudo-terminal and a
  direct desktop guest joined a loopback host. Eight edits included a
  music box and wall. All three clients saw world checksum `25fc85e4`
  before and after server restart. Inventory hashes `89d8dba8`,
  `cfdc63fc` and `e818110a` persisted in guest order. Both serial sessions
  closed normally. The Tekko loopback interface returned to its prior state.

### Rendering

Both terrain threads claim six rows at a time. An upper bound on terrain
height in each quadrant lets upward rays miss the world without walking
empty cells. Single-thread rendering disables this shortcut. The 19 desktop
screens matched pixel for pixel with and without it. Before the new UI
was added, the renderer changes also matched all 18 previous captures.

| Tekko, 180 frames per run | Total | Median | p95 | Peak |
| --- | ---: | ---: | ---: | ---: |
| Low detail, first | 3265 ms | 18 ms | 19 ms | 20 ms |
| Low detail, second | 3265 ms | 18 ms | 19 ms | 22 ms |
| High detail, first | 6634 ms | 35 ms | 45 ms | 63 ms |
| High detail, second | 6483 ms | 35 ms | 43 ms | 48 ms |

The 0.4.1 high-detail run measured 39 ms median, 50 ms p95 and 80 ms
peak. Both 0.5 runs improved these timings. Occasional slow frames remain.
Before relaunch, slots 6 through 9 were separately copied to
`pre-market/saves` under the development install and verified with SHA-256.

## 0.6 Homestead

The installed ARM game SHA-256 is
`494422900f65f4c48d293b8810a07a9cfab92752e42804b0fda8229444402c00`.
The 0.5 executable, playtest and manifest are in pre-homestead.
The new version preserves the 0.5 save format. The guest handshake
now verifies the pattern set so an older host cannot interpret a
three-material building as an ordinary placement.

### Gameplay coverage

Run `src/build/lumenwild --homestead NEW_DIRECTORY`. The route drives
normal movement, aim, equip, craft and use commands. In Haven the
player buys sand from Pip, mines seven stone, makes cut stone and
glass and meets Moss and Sol at the eastern market. The route saves
and reloads after the first exchange, earns all three plans, returns
to camp, builds the garden, plants a seed and harvests the crop.
The Creative route builds both shelters, starts the oven, sets a
respawn point, reloads and waits for the pies to finish.

Both routes passed on desktop and one Tekko. Slots 4 and 5 and both
gameplay captures matched byte for byte on ARM and desktop. The
previously empty slots on the handheld received those saves. Original
slot checksums for slots 6 through 9 were unchanged. The two menu test
captures for the planner and request tracking also matched.

The simulation tests cover missing materials, a blocked corner, a second
player inside the footprint, trust restrictions, exact material charges,
indoor respawn, vault storage and withdrawal after reload. Address and
undefined behavior sanitizers passed those tests, both new routes and
a round trip with a copy of a 0.5 village save.

The desktop SDL test opens the planner, attempts the locked lodge, then
selects Single to repair a wall after mining the center plank. The desktop
network suite used two serial pseudo-terminal pairs and one loopback
guest. All three inventories and the shared world survived server restart.

### Terrain

The horizon cache uses eight direction sectors and invalidates when the eye
changes column or one-sixteenth block elevation, or a column changes height.
Single-thread rendering bypasses the shortcut. All 21 desktop capture
pairs were identical. The sky test sampled 2.4 million upward rays across
five worlds and terrain edits. Every ray skipped by the optimized path
also missed with full voxel traversal.

The first 0.6 handheld run overlapped a USB transfer. Low detail measured
22/29/38 ms and high detail 60/81/88 ms (median/p95/peak). That run
used a preliminary 64-sector renderer. A desktop comparison also found
extra work. The final revision uses eight sectors and shares the origin
and vertical traversal parameters across each scanline.

Across four desktop runs of 180 high-detail views at camp, median paint
time was 1.346–1.387 ms versus 1.413–1.428 ms for 0.5. These timings
exclude presentation. A separate 540-view comparison covering camp,
village and elevated cameras matched 0.5 pixel and depth hashes.

The final ARM game SHA-256 is
`f38723f00db8b12d1bed60982fcf6fe136bcb093f5bdc1fb5061e9f9d0112cba`.
All seven manifest entries verified. Both new gameplay routes passed
again with the final executable.

### Homestead on Tekko One

Two runs of `sh launch.sh verify` on one handheld used KMSDRM, OpenGL ES 2
and two terrain threads. USB file transfers waited until rendering finished.
Each row covers 180 frames. Lower times are better.

| Run | Detail | Total (ms) | Median (ms) | p95 (ms) | Peak (ms) |
| --- | --- | ---: | ---: | ---: | ---: |
| 1 | Low | 3264 | 18 | 19 | 19 |
| 2 | Low | 3265 | 18 | 19 | 19 |
| 1 | High | 6146 | 33 | 41 | 51 |
| 2 | High | 6075 | 33 | 40 | 43 |

The separate [route measurements](measurements/tekko-homestead.csv)
cover five scenes at two draw distances, 60 frames per scene and distance.
All 21 reference images matched byte for byte across the two handheld runs
and the desktop dual-thread run.

The [11-second replay](measurements/tekko-homestead.mp4) shows a wall going
up, the planner, a center plank being mined and replaced, and the shoulder
camera. The plank count went from 16 to 10, back to 11 on mining and
down to 10 after repair. The full test also passed crafting, vault storage,
save and reload, world copying, backup preview and corruption warnings
in an isolated directory. Existing saves retained their post-exit checksums.

The playtest injected SDL button events on the handheld. Physical button
feel and speaker quality still need human evaluation. The capture uses
the game mixer at 22,050 Hz mono and 15 frames per second. Both music
and effects produced nonzero samples, including two placement cues,
one mining hit and one break cue. ALSA opened successfully.

### Forge Fair on Tekko One

The installed 0.7 game SHA-256 is
`04883aacbfe0554bfdd17565c1a86c1b0c801210aaa2a1073b81a462e93f73e5`.
All seven manifest entries verified. The previous executable, playtest
and manifest remain in pre-forge on the development handheld.

The ARM simulation suite ran against disposable saves. It rejected
remote and busy ovens, crafted glass and a partial batch of bricks,
traded cedar and bricks for gear materials, crafted boots, rejected a
trade after closing and recovered the boots on reload. The test calls
the simulation directly for trading and crafting. The separate
[SDL replay](measurements/tekko-forge.mp4) exercised wall placement,
mining, repair and camera switching through injected inputs. The full
session passed inventory, vault, save recovery and world copy checks.
The game mixer recorded music and effects, with a combined peak of
25,727. The replay captures mixer output, so speaker quality remains
a listening test. All existing saves matched their pre-test checksums.

Two 180-frame sweeps per detail level ran on one handheld with two
terrain threads. The first run included serial status queries. Frame
times are close to 0.6, with a higher worst frame on the first run.

| Run | Detail | Total (ms) | Median (ms) | p95 (ms) | Peak (ms) |
| --- | --- | ---: | ---: | ---: | ---: |
| 1 | Low | 3283 | 18 | 19 | 28 |
| 2 | Low | 3265 | 18 | 19 | 19 |
| 1 | High | 6178 | 34 | 42 | 57 |
| 2 | High | 6120 | 33 | 41 | 47 |

The [scene timings](measurements/tekko-forge.csv) cover two distances
per scene. All 21 reference images matched across both Tekko runs and
the desktop suite. Desktop tests also passed three-peer restart and
inventory checks, both terrain thread modes, the 64-bar day and night
score, and a headless AddressSanitizer and UndefinedBehaviorSanitizer run.

### Glowdeep on Tekko One

The 0.8 ARM executable has SHA-256
`0da3e46e8785520c48180a648286b838fae0ccb9d0a9f57dc3a9830d8a6081eb`.
All seven manifest entries verified. The previous game, playtest and
manifest remain in pre-glowdeep. The new Expedition entrance save went
into empty slot 2. Every existing save retained its checksum.

The desktop and Tekko executables ran `--glowdeep` with fresh directories.
Player commands walked from camp to both roosts, fed both moths,
retried each feeding, saved and reloaded each bond, mined copper,
crafted a drill, extracted sunstone and returned to Pip for four pies.
The [three route views](measurements/glowdeep.png) and slot 2 save
matched byte for byte. A separate SDL button replay on the Tekko passed
wall placement, mining, repair, camera switching, inventory, vault,
copying and recovery checks. These were automated runs.

The desktop suite walked both branches and returned on seeds 1 through
40. A simultaneous feeding test charged one berry and restored the bond
and inventories from a snapshot. The three-peer desktop restart test
passed with two serial pseudo-terminals and one direct loopback connection.
Network revision 16 requires matching clients. A 0.7 island loaded with
its original grazers and completed east village progress. Headless
AddressSanitizer and UndefinedBehaviorSanitizer runs covered the new
route and simulation suite, including cave and surface hunger ticks.

One two-thread Tekko verification run produced 21 reference frames
matching desktop and [ten scene measurements](measurements/tekko-glowdeep.csv).
The 180-frame low-detail sweep measured 18/19/36 ms and high detail
33/39/48 ms (median/p95/peak). World generation measured 129 ms in this
run, up from 38–39 ms in the two 0.7 runs. More runs are needed to
establish whether this startup difference persists.

### Sunfin Lagoon on Tekko One

The 0.9 save format appends a per-player line, fish count and air usage,
plus a flag for the new lagoon. The reader still accepts both earlier
format signatures. The desktop migration check opened copies of 0.7 and
0.8 islands, verified east village trust and both moth bonds respectively,
saved a catch, reopened the worlds, checked unchanged terrain hashes and
read the old backups. Older executables cannot read a newly written
0.9 save. Multiplayer uses revision 17.

The [lagoon route](measurements/lagoon.png) starts with a fresh
Expedition player and uses ordinary simulation commands. It walks from
camp to the pier, reels too early, casts again, saves and reloads the
line, catches a sunfin, reloads the catch, cooks two pies, dives through
the arch, mines jadite, surfaces, climbs back onto the pier and reloads.
The desktop tests also cover 40 island approaches, missed bites,
cancellation, a full basket, a full food stack, two independent players,
snapshot restore, air depletion and recovery.

The first ARM build measured 124.751 and 124.806 ms for world generation
in [two verification runs](measurements/tekko-lagoon-before.csv).
A separate headless benchmark on the same handheld timed the skyline
rebuild across five seeds. Column scans took 12.5–13.4 ms and layer
scans took 3.5–3.7 ms. The layer scan follows the world's contiguous
memory layout. The desktop suite compares all heights against column
scans on 40 seeds. Individual block edits still refresh one column.

The installed ARM game SHA-256 is
`48246a9dfcb94172e806ff0efc6d04cf54a8a926751852cf0ef8f729ff0b7c5c`.
Both ARM builds passed the automated lagoon route. All three scene
captures and the pier save matched desktop byte for byte. Each
build also passed a separate SDL hardware replay for building, mining,
repair, switching cameras, inventory and saving. This replay uses
injected input. The lagoon route tests simulation commands and captures
frames directly, so it cannot assess controller feel or speaker quality.

Desktop checks passed on the final build, including the three-peer
restart suite and all 21 single-thread versus dual-thread images.
Headless AddressSanitizer and UndefinedBehaviorSanitizer runs covered
the lagoon route, tide tests and simulation tests.

The [final route data](measurements/tekko-lagoon.csv) recorded generation
at 46.035 and 46.244 ms. These numbers cover generating the island only.
All 21 reference images agreed between Tekko runs and with desktop.
Each sweep below used two terrain threads and 180 frames.

| Run | Detail | Total (ms) | Median (ms) | p95 (ms) | Peak (ms) |
| --- | --- | ---: | ---: | ---: | ---: |
| 1 | Low | 3265 | 18 | 19 | 20 |
| 2 | Low | 3265 | 18 | 19 | 19 |
| 1 | High | 6385 | 35 | 41 | 52 |
| 2 | High | 6332 | 35 | 41 | 53 |

The high-detail median was 2 ms above the single 0.8 measurement.
Low detail remains the recommended handheld setting.

The pier demo was copied into empty slot 1. Slots 2–9 and the existing
backup retained their checksums. The prior build and a verified copy of
the saves remain under pre-lagoon on the development handheld.

### Lumenwild 1.0 on Tekko One

The installed game SHA-256 is
`70dd7bb401f1b9162243822c6c4ee481ae39738db215acf473902ddf0f14bdec`.
The timing runs used the earlier 1.0 build before the HUD adjustment,
`76221b479d784bbbb98b65b4cda88c053eb5c8681db25df755a6b218c82afb81`.
The handheld verified all seven manifest entries. Co-op revision 18
adds single-item vault operations. The world format is unchanged from 0.9.

Run `./src/build/lumenwild --panels NEW_DIRECTORY` with an unused path
to build a disposable camp, craft and place a vault, then test the
inventory controls. The route pins a plank, stores and withdraws one
item at a time, transfers stacks, saves, reopens and checks the belt.
It tests recipe depletion, an empty filter, full stacks and out-of-range
storage. The route also reloads a dive with seeds selected and checks
that the planting hint leaves the air meter visible. All five panel
images matched desktop byte for byte, including the
[four inventory and world screens](measurements/inventory-1.0.png).
The [desktop replay](measurements/reef-1.0.mp4) captures the dive,
both camera views and menu input with the game audio mix.
The earlier handheld build also matched the lagoon swim image.
The desktop panel, lagoon and simulation tests also passed with
AddressSanitizer and UndefinedBehaviorSanitizer.

The final handheld SDL replay placed, mined and replaced a plank.
The pack count went from 10 to 11 and back to 10. It checked camera
collision, inventory navigation, save recovery and reload in a disposable
world. All nine original slots and their associated files matched their
backup checksums before relaunch. ALSA opened and both music and effects
produced samples. The replay injects SDL input. Physical button feel and
speaker balance still need a hands-on check.

Inventory pages cover the screen and now skip terrain rendering.
A desktop single-thread comparison of 180 high-detail paints per
page measured 2.85–3.02 ms in 0.9 and 0.023–0.024 ms in 1.0 for the
pack, workbench and vault. This measures CPU paint time only. Gameplay
in the same comparison measured 2.94 and 2.98 ms respectively.

Two handheld runs used two terrain threads. All 21 reference frames
matched desktop and each other. [Scene data](measurements/tekko-1.0.csv)
includes generation times of 44.0 and 48.3 ms. Each row below covers
180 frames including presentation.

| Run | Detail | Total (ms) | Median (ms) | p95 (ms) | Peak (ms) |
| --- | --- | ---: | ---: | ---: | ---: |
| 1 | Low | 3265 | 18 | 19 | 21 |
| 2 | Low | 3265 | 18 | 19 | 21 |
| 1 | High | 6402 | 35 | 41 | 50 |
| 2 | High | 6408 | 35 | 41 | 69 |

Median and p95 gameplay times matched 0.9. The second high-detail run
had one 69 ms peak. Low detail remains the smoother setting.

### Courtyards 1.1 on Tekko One

One Tekko One ran the ARM game with SHA-256
`aee97a82c9ccde0c9834b066e203eae072ad9abfe201d77b992108bcf8bbba82`.
The five-bit construction field requires co-op revision 19. Save layout
and command size are unchanged.

- `--courtyard` placed 24 greenhouse blocks, planted a watered bed and
  placed 17 pavilion blocks. The crop ripened. Sol walked around a plank
  on the way home in rain and finished the trip after a mid-route reload.
  Both handheld frames matched desktop byte for byte.
- Desktop tests checked exact inventory charges, missing materials,
  queued placements, a blocked lane with a hole and competing visitors.
  AddressSanitizer and UndefinedBehaviorSanitizer passed the simulation
  suite and courtyard route. The full suite included three guests, two
  serial PTYs, a server restart and 21 single/dual renderer comparisons.
- The first SDL controller replay counted 16 plans and selected the
  wrong plan after the list grew to 18. The corrected replay derives the
  button sequence from the list length. Desktop and Tekko both passed
  building, mining, replacement, camera, inventory and save recovery.
  The Tekko produced 117 particles, 50 sounds and music and effects
  peaks of 14878 and 14685. These tests inject SDL events. Speaker
  balance and physical controls need a hands-on check.

All 21 handheld reference frames matched the desktop. The first high
detail run overlapped a USB transfer and measured 40 ms median and
66 ms p95. A repeat with idle USB measured 35 ms median, 40 ms p95
and 41 ms peak. Low detail measured 18 ms median and 19 ms p95 in
both runs. Each run presents 180 frames per detail level.
[Scene measurements from the idle run](measurements/tekko-1.1.csv)
cover ten scene and range combinations. A desktop experiment shortening
sky rays showed no consistent benefit and was dropped.

Before relaunch, all nine original save slots and companion files matched
their pre-install checksums. The launched game owned the active ALSA
playback stream.

### Night Market 1.2 on Tekko One

One Tekko One ran ARM game SHA-256
`e9512be8a5b1a2080f2d5f8d05659a8d50c687bee3f8032092cc4bc0623df4bf`.
The co-op revision is 20. The state layout is unchanged. Trust 4 is a
new value that older releases will reject.

- The `--fair` Haven route began with a fresh island. It earned three
  requests, built the garden, mined more stone and used the filtered
  workbench at an oven. The fourth delivery left two mosaic and four
  copper. The route saved before the two trades, reloaded, traded with
  Moss and Sol, made boots, then saved and reloaded again. Five frames
  and the pre-trade save matched desktop byte for byte.
- The simulation suite covered a locked recipe, stack and reward limits,
  duplicate delivery, village independence, friendship prices, dawn
  closing and invalid trust. AddressSanitizer and UndefinedBehaviorSanitizer
  passed that suite and the fair route. Desktop networking tested three
  guests, two serial PTYs and inventories across a server restart.
- The Tekko SDL replay built, mined and replaced a plank. It passed camera,
  inventory, backup and recovery checks. The game emitted 117 particles,
  50 sounds and music and effects peaks of 14878 and 18167. The
  [trade clip](measurements/fair-1.2.mp4) uses the live desktop SDL
  game with scripted inputs and the game mixer. Speaker balance and
  physical controls still need hands-on evaluation.

All 21 standard Tekko screenshots matched desktop. The standard camera
rotation uses 180 frames per setting and includes presentation. It does
not measure the night market specifically. [Scene timings](measurements/tekko-1.2.csv)
cover ten additional scene and range combinations.

| Detail | Median (ms) | p95 (ms) | Peak (ms) |
| --- | ---: | ---: | ---: |
| Low | 18 | 19 | 36 |
| High | 35 | 41 | 50 |

The original nine slots and companion files matched their pre-install
checksums. The demo profile in `demos/night-market-1.2` under the game
directory contains the pre-trade world in slot 1. It is separate from
the normal launcher profile. The game launched with ALSA running.

### Copperleaf Grove 1.3 on Tekko One

One Tekko One ran the game with ARM SHA-256
`5e4b14d683b6b438c262db6fbb047d3415e6fe16ff98e2106ced69b8ac3c97ca`.
Wire revision 21 adds the arbor plan and new world materials. Earlier
saves retain their existing terrain. A desktop round trip of a 1.2
night-market save retained the world checksum, the ordinary grazer,
the open market and the player's boots.

- `--grove` walked uphill, fed Fern and reloaded during the escort.
  Fern waited when the player fell behind. The route followed her to
  the dig, mined copper, harvested berries and cedar, crafted five lamps
  and built the arbor. Both canes grew from the shared world clock.
  The route harvested two berries and verified the pack and plant after
  reload. Six images and the three playable saves matched desktop byte
  for byte. [See four screens](measurements/grove-1.3.png).
- The headless test reached Fern and uncovered copper on 40 island
  seeds. Two simultaneous feeders paid one berry. A blocked path and
  missing floor stopped Fern. A guest resumed the escort and a snapshot
  restored the active dig. Glass and a previously mined cell survived
  the dig. The test also checked full packs, duplicate picking and a
  failed build's inventory. The simulation, grove tests and full route
  passed AddressSanitizer and UndefinedBehaviorSanitizer.
- The desktop network test ran three guests with two serial PTYs and
  verified the world and inventories after restart. This was the regular
  build replay. The two-feeder test exercised the shared simulation
  directly. No second handheld was used.
- The Tekko controller replay placed, mined and restored a plank.
  It checked both camera views, inventory, save recovery and reload.
  It registered 117 particles, 52 sounds and music and effects peaks
  of 14878 and 14408. The [desktop recording](measurements/grove-1.3.mp4)
  uses live SDL input replay and mixer output from the first 1.3 build.
  Physical button feel and speaker balance require hands-on evaluation.

All 21 standard handheld images matched the desktop reference. The
[scene timings](measurements/tekko-1.3.csv) cover ten scene and range
combinations. The camera rotation test below presents 180 frames per
setting. It measures the standard route, not the grove specifically.

| Detail | Median (ms) | p95 (ms) | Peak (ms) |
| --- | ---: | ---: | ---: |
| Low | 18 | 19 | 19 |
| High | 35 | 41 | 68 |

Low detail remains the smoother choice. Both medians and p95 values
matched 1.2. High detail peaked at 68 ms, up from 50 ms in the 1.2 run.

All nine original slots and companion files matched the backup checksums.
The development Tekko launched with the separate `demos/copperleaf-1.3`
profile and an active ALSA stream. The normal game launcher still uses
the original profile.

## The Beacon Trail 1.4 on Tekko One

Tested on one Tekko One and an x86-64 Linux desktop. The ARM game SHA-256
was `47c52fe8ab75016824b4c09d32177128d4b717a6516fba7146b93767d553d951`.
The three-game launcher passed its seven screen checks. Only Lumenwild,
its playtest executable and its manifest changed on the handheld. All
seven installed manifest entries passed. The rollback copy in
`pre-1.4` includes all nine existing saves, their backups and locks.

### A complete Expedition

Run `sh src/test.sh` for the suite. For the campaign alone, build the
desktop target and run `./src/build/lumenwild --expedition "$PWD/beacon-run"`
with a directory that does not exist. On both architectures the run used
the actual game executable and a disposable profile. It called the menu
button handler and sent movement, look, mining and use commands to the
simulation. It ran offscreen without waiting for wall-clock time. No player
teleports beyond the menu's Recall command, remote shrine hits, injected
resources, manual deed awards or world edits were used in this run.

- Created Expedition seed 1701 from the title in slot 10. Descended to
  the two roosts, mined seven copper and three sunstone, made a drill,
  a core and a vault. Saved and left from the cave, then resumed.
- Picked and replanted three sunfruit, built a six-block wall, placed two
  lamps and a vault, stored nine fruit, left, resumed and withdrew them.
- Walked to the northwest, northeast and southeast shrines and activated
  each at arm's reach. Recalled to camp, spent the core and lit the altar.
  Checked the won state, terrain digest, score, six deeds and beacon block
  across Save and Leave. Waited for the victory banner to clear, flew and
  switched cameras. Copied the resulting world to slot 11.
- Both machines reached tick 4273 with score 827 and zero deaths. All ten
  BMPs matched by SHA-256. The [six-frame contact sheet](measurements/beacon-1.4.png)
  comes from that route. The separate renderer fixture named `won` only
  tests layout. The campaign establishes progression.
- Desktop tested all four roads on 40 additional seeds and both cave
  branches on each seed. AddressSanitizer and UndefinedBehaviorSanitizer
  passed the campaign and the simulation suite. The desktop SDL test
  built, mined and rebuilt, counted 117 particles, tested both cameras,
  checked slot copying and exercised corrupt-save recovery. The mixer
  test checked three seal chords and the seven-note victory sequence.
  All 21 desktop render captures matched in both thread configurations.

### One physical USB guest

A Linux server hosted a new Expedition. Guest 2 ran the installed ARM
binary through the Tekko USB serial tunnel. Guests 1 and 3 ran on Linux
over direct TCP and a pseudo-terminal respectively. The three probes
placed a music box, a wall and a plank. Each saw three guests, world
`1307645a` changing to `dfc1c851`, and the same final checksum after host
restart. Inventory hashes in guest order were `89d8dba8`, `cfdc63fc`
and `e818110a` before and after restart. Both tunnels closed normally.
The console loopback interface returned to its original down state.

### Handheld input and existing saves

The stock SDL build lacks the dummy video driver. To leave the active
game on screen, the ARM input and renderer checks used a temporary
SDL 2.32.10 library loaded only for the two test processes. Both used
offscreen video and a dummy audio sink. The campaign and USB probe used
the installed binary with the system libraries. No system library changed.

The SDL event sequence built the wall at tick 1154, mined the middle
block at 1205 and replaced it at 1236. Plank counts went from 16 to 10,
11 and 10. The mixer produced 157,927 music samples and 49,402 effects
samples, with 238,691 nonzero output samples. The camera, inventory,
fallback and save-copy assertions passed. All 21 renderer captures
matched desktop by SHA-256. These checks measure generated samples and
scripted input. They do not establish speaker quality or manual play feel.

The original profile still matched its pre-install checksums after testing.
A second, private archive was transferred off-device and checked against
the same manifest. In a disposable extraction, 1.4 opened, saved and
reopened all nine primary worlds with identical terrain hashes. No fallback
was needed. Test profiles and the temporary SDL library were removed from
the Tekko.

## Hearthlight 1.5 on Tekko One

The tested ARM executable has SHA-256
`20a03b96d72b16946a91c6ba85b0ee27d7d449be2b82f23cb8d6581c240fa2cb`.
All seven package checksums passed after installation. The launcher on
the device matched the packaged script. The original nine primary saves,
backups and locks matched their pre-test hashes. On Linux, disposable
copies of all nine worlds loaded, saved and reloaded with unchanged terrain.

### Live launcher and normal play

On one Tekko One, Linux virtual keyboard events navigated the actual
three-game home menu to the third row. The supervisor launched the installed
game with its usual `--play /home/player/.local/lumenwild` arguments. The
game opened KMSDRM, OpenGL ES 2 and ALSA and detected the GA36-MB pad.
ALSA reported playback running under the game PID.

In a previously empty slot 18, the run moved, aimed, placed a plank,
opened the atlas, saved and left. It reopened the same world, mined that
block, saved and left, then resumed again, switched to third person,
replaced the plank, opened the inventory and workbench and saved.
The checks below come from decoding each saved world independently.

| Save tick | Block at 65,18,64 | Planks | Terrain SHA-256 prefix |
| --- | --- | ---: | --- |
| 1500 | Plank | 15 | 026fbbe8fa70 |
| 1528 | Air | 16 | 872393f20a9b |
| 1583 | Plank | 15 | 026fbbe8fa70 |

Both complete plank terrain hashes matched. Exiting via the title returned
to the device launcher. The run reported 343,907 gameplay music samples,
31,900 effects samples and 2,526,470 nonzero output samples. These numbers
establish signal generation and playback activity. Speaker fidelity and
the feel of the physical controls still need human assessment.

### Failure, recovery and all four modes

Run `sh src/test.sh` from the repository root. It creates isolated profiles.
After a desktop build, `./src/build/lumenwild --lifecycle "$PWD/mode-run"`
replays the mode transitions in a new directory. The campaign and lifecycle
runs use simulation commands and menu handlers at accelerated speed.

- Expedition, Haven and Creative each placed a block, resumed from disk,
  went underwater and reloaded again. The test checks inventory charges,
  drowning, respawn, retained stock and the peaceful modes' unlimited air.
- The pre-fix idle Dusk Rush run recorded 64 deaths at the camp spawn.
  The new hearth keeps wisps out. A separate night walk checked that
  hostile contact still caused damage outside the protected area.
- Dusk Rush ran to one second remaining, saved and resumed, lost at the
  deadline, reopened the result and retried the seed in another slot.
  The retry completed all six deeds and reached day four with victory
  intact. The previous loss remained readable. The separate Expedition
  also completed all six deeds. Both reached flight at tick 4273 with
  score 827 and zero deaths. All 14 lifecycle and 10 Expedition BMPs
  matched between the installed ARM game and desktop.
- Desktop tests simulated interruption between save renames, truncated
  the pending file, verified recovery order and copying, and obstructed
  the write path. A failed save kept the game open. Retrying succeeded.
  AddressSanitizer and UndefinedBehaviorSanitizer passed the lifecycle,
  Expedition, interruption and simulation tests.

### Native rendering and multiplayer

The native SDL input test built a wall at tick 1157, mined its center at
1207 and rebuilt it at 1239. It recorded 117 particles and 52 sound events,
then passed camera, inventory, backup and copy checks. Native verification
matched the 21 desktop renderer captures. Default detail took 18 ms median
and 19 ms p95 across 180 frames. High detail took 35 ms median and 41 ms
p95. [The ten scene measurements](measurements/tekko-1.5.csv) include the
render distance, paint time and peak memory. Earlier offscreen runs used
a temporary SDL library. The native repeats used the stock drivers.

The graphical co-op test runs the game in two processes. Use fresh
directories with `--check-host` followed by `--check-guest` on loopback,
or `--check-usb` on a Tekko with the serial bridge connected. These
diagnostic switches send scripted SDL events and restrict the host to
loopback. They exercise menu selection, live movement of the camera,
construction, the journal, leaving and host reload.

- The physical Tekko used the USB join row and its native display and audio
  drivers. The guest built a six-block wall. Its pack went from 16 planks
  to 10. The desktop host retained 16. Both saw world `d25ca412`, which
  the host saved and reopened with the guest's inventory intact.
- A separate headless run used one Tekko over USB and two desktop guests.
  The probes aimed from their actual arrival positions and checked the
  music box, six wall blocks and separate plank. All peers saw `778cd98b`
  and kept their distinct inventories after server restart. Two physical
  handhelds and macOS were outside this one-Tekko run.

## Sky Sail 1.6

Installed the game and test executable on one Tekko One. All seven package
entries verified on the device. The installed game SHA-256 is
`22a37e4e2aa981b3f34f41a66fd24e2c47faa1f4977bf8a1e1d4883ce996cb86`.
The previous binaries and manifest remain in `pre-1.6`. The launcher,
USB helper and save format are unchanged.

### Movement, mining and playback

- The live SDL test starts from an Expedition save prepared by walking
  into the cave, mining three copper and crafting the drill. On the Tekko,
  controller and mouse events mined three more blocks at ticks 1681, 1712
  and 1749. The run recalled to camp, switched views, walked, jumped and
  saved. Reload found the drill, three copper and player X of 61.74.
  The mixer ran for 11,264 powered samples with three hit and three break
  cues. On desktop, the motor periods measured 174 samples under light load
  and 219 under heavy load at 22,050 Hz. The motor returned to silence.
- The [desktop recording](measurements/motion-1.6.mp4) uses the actual
  framebuffer and mixer. The shoulder camera retracts near obstructions.
  The separate guest test checked backward movement, foot contacts,
  repeated frames, stopping, recall and departure.
- The Tekko built a six-block wall, mined the center and replaced it.
  The recorded plank counts were 10, 11 and 10. The camera, vault, pack,
  recipes, damaged-save warning and copy tests passed. The 10 Expedition,
  14 lifecycle and 21 renderer BMPs matched desktop by SHA-256.
- The one Tekko joined a desktop host through the USB menu. The guest
  spent six planks and the host reopened world `d25ca412` with the guest's
  ten planks intact. In a second run with two desktop guests and the Tekko,
  all three kept their inventory digests and world `778cd98b` after restart.

### Long runs and recovery

The desktop soak filled all 18 slots with different seeds, including 0 and
999999. Four timed runs reached loss and fourteen ran for 108,000 ticks
each. Combined, 1,637,200 ticks represent 15 hours and 9 minutes of
accelerated simulation. All 456 checkpoint reloads matched the full state
and terrain digest. This measures simulation and persistence, not battery
life or uninterrupted real-time play. AddressSanitizer and
UndefinedBehaviorSanitizer passed the desktop lifecycle, Expedition,
interrupted-save and simulation routes.

### Reopening saves through normal play

Run `sh src/test.sh` on Linux. To repeat the last stage with a desktop build
and two fresh directories, use these commands from the repository root.

```sh
./src/build/lumenwild --lifecycle src/build/mode-source
sh src/replay.sh build/mode-source build/mode-replay
```

The first command creates five saves using simulation commands and menu
handlers. The second copies the saves, starts the regular game with
`--play`, sends SDL button events through a process-local test library,
waits for exit, then independently decodes the saves. The event driver
has no access to the game's state through its API. The ARM repeat used
the installed game binary with the event library supplied only to that
run. Neither test library ships in the launcher.

| Tekko slot | Result after menu replay | Tick |
| --- | --- | ---: |
| 1 | Expedition resumed, plank still placed | 2305 |
| 2 | Haven resumed, plank still placed | 2562 |
| 3 | Creative resumed, 99 planks retained | 2531 |
| 4 | Original Dusk Rush loss retained | 32400 |
| 5 | Day four, three seals, victory retained | 32485 |
| 6 | New Dusk Rush retry from slot 4, seed 1701 | 1186 |

The installed game reported 293,077 gameplay score samples and 48,769
effects samples. The device detected its GA36-MB pad. Another game held
the screen and speakers, so the initial 1.6 SDL runs used a temporary library
with offscreen video and dummy audio. The temporary files were removed,
the original save manifest passed, and the other game remained running.
A second pass on the same handheld used its stock drivers, as detailed below.

### Native 1.6 launch and outcomes

The standard three-game launcher started the installed 1.6 game with
`--play /home/player/.local/lumenwild`. These sessions used Linux virtual
keyboard events, KMSDRM, OpenGL ES 2 and ALSA. No input library was loaded
into the game. The original save files passed their checksum check.
The first session reported 1,212,963 gameplay music samples, 34,796
effects samples and 2,497,632 nonzero output samples. ALSA reported
active playback under the game PID at 22,050 Hz, mono, signed 16-bit.

In a new Dusk Rush world, slot 18, moving right, looking down and using
a plank changed the map. Mining restored its starting terrain. After
leaving and reloading, switching camera and replacing the plank restored
the first build. The table shows terrain digests from independent save
reads. The game also opened the pack, workbench and map.

| Tick | Action | Planks | Terrain |
| --- | --- | ---: | --- |
| 1686 | Before building | 16 | 1307645a |
| 2424 | Place | 15 | e0472f8e |
| 2703 | Mine | 16 | 1307645a |
| 2792 | Reopen and replace | 15 | e0472f8e |

A second launcher run used two snapshots earned by the desktop lifecycle
route. The test build exported them before the final action or deadline.
No inventory, clock or world edits were made to the snapshots.

- Slot 16 started at tick 32,370. The live game lost at tick 32,400.
  The retry action opened seed 1701 in empty slot 10. Saving the retry at
  tick 1354 retained the original loss.
- Slot 17 started at tick 4116 with the three seals and core. Using the
  hearth in the running game changed the terrain from `2ca91d8d` to
  `caa558a7` and saved victory at tick 4152. After a menu reload, toggling
  flight, ascending and moving north changed the saved position from
  (64.50, 18.00, 66.50) to (64.50, 24.24, 53.27) at tick 4660.
- The separate native SDL drill run recorded 12,800 powered samples,
  three strikes and three breaks. The native renderer matched all 21
  desktop BMPs. For 180 frames each, default detail measured 18 ms
  median and 19 ms p95. High detail measured 35 ms median and 41 ms p95.
  See [the native route](measurements/tekko-1.6.csv).

### Continued play, controller paths and co-op

After the win, 12 circuits of held movement, turning and rally inputs
ran over four minutes. [The 12 observations](measurements/tour-1.6.csv)
start at the end of the first circuit. Each reads the last durable save,
so adjacent observations can show the same tick. Resident memory ranged
from 19,884 to 19,952 KiB. All 12 reported five threads and running ALSA
output under the game PID. On day two, food ran out and HP dropped to
six. The next distinct save showed one death, a full health and food
meter, the drill, three seals and the win. Saving, leaving and reopening
preserved these at tick 12,579. This was a short endurance check.
It does not establish battery life or stability over hours of real play.

The physical GA36-MB mapped all 14 game buttons and six axes. Its four
stick axes were within 0.059 of center and the two triggers at zero. A
separate run selected a Linux virtual controller in the supervisor's
normal `--play` process, using a fresh profile. Both sticks changed the
saved position and aim. The left trigger placed a plank, the right
trigger mined it after reload, and the left trigger replaced it after
another reload. The saved plank counts were 16, 15, 16, 15 at ticks
1100, 1200, 1259, 1410. The shoulder camera preference was also saved.
The virtual controller used SDL's own mapping for that device.

The handheld then ran `--check-usb` with the stock display and audio
drivers. Both the handheld and the Linux desktop host agreed on world
`d25ca412` with ten guest planks after building. The host reopened that
world with the same digest and guest count of ten planks.

All temporary test profiles and tools were removed from the Tekko.
The complete pre-run and post-run Lumenwild save manifests matched.
The launcher returned to the previous game and its new checkpoint file
was read on load. The original checkpoint's hash stayed unchanged.

Physical button feel, printed-label correspondence and speaker quality
require hands-on assessment. The measured audio and SDL mappings cannot
establish those qualities.

### Repeating the checks

Run `sh src/test.sh` on Linux for both the normal lifecycle tests and a
second build with `LW_HANDOFF`. That build exports the two earned
snapshots to a fresh test directory. The ordinary desktop binary then
plays through the last second, retry, beacon activation, reload and
flight via SDL events. The optional snapshot export is excluded from
the packaged game. The shorter two-directory example above still works
without the extra snapshots.

To inspect saves without opening them for play, compile the read-only
tool and pass it specific files. It reports each file separately,
including invalid or missing files. It never promotes a backup. The
controller checker prints SDL bindings and axis positions, and returns
a nonzero status for an unavailable controller or missing controls.

```sh
cd src
mkdir -p build
cc -std=c11 -O2 -DHEADLESS savesummary.c -lm -o build/savesummary
./build/savesummary ../saves/isle1.lw
cc -std=c11 -O2 $(pkg-config --cflags sdl2) padcheck.c $(pkg-config --libs sdl2) -o build/padcheck
./build/padcheck
```

## Sky Sail 1.6.1

The installed game SHA-256 is
`1b6d3a248ba6aa84be2d0a1293b0829ed810e6a6184cd2434db24c32671f583a`.
The previous executables and manifest are in `pre-1.6.1`.

### Simultaneous construction and quest actions

On 1.6, three players could place an inn, greenhouse and pavilion in a
single tick and consume all 64 available edits. A fourth player received
a seal but the gold block stayed in place. The same ordering affected the
beacon. Quest credit now depends on a successful terrain change. Each
tick can fit four 25-cell plans and four two-cell removals. The sender
splits updates into ordered messages of up to 64 edits for protocol 21.

The regression uses generated Creative terrain, four player commands
and the production simulation. The tests collected a seal and lit the
beacon in separate 65-edit ticks. A third run placed four gables with
100 edits. All three compared the receiver's state and terrain to the
sender over a local stream and verified the terrain and quest on disk.
The desktop run passed AddressSanitizer and UndefinedBehaviorSanitizer.
The first ARM run stopped when the test listener could not bind to the
inactive loopback interface. With loopback temporarily enabled, all
three cases passed on the Tekko. Loopback was returned to its prior state.
These cases use four players on one simulated island, not four devices.

### Installed patch verification

The three-game launcher opened the ordinary game in its default save
directory. A fresh Expedition in empty slot 18 built at tick 1173, saved
and left. On resume it mined that plank at tick 1220. The inventory went
from 15 back to 16, and terrain changed from `e0472f8e` to `1307645a`.
The title exited back to the launcher. This run used keyboard events.

The supervisor also ran the installed `--play` executable with stock
KMSDRM, OpenGL ES 2 and ALSA in a disposable directory. The process-local
SDL button driver ran the nine-slot test, including all four modes,
the final second of Dusk Rush, retry, using the core, saving, reopening
and enabling flight. Independent save reads verified both outcomes.
The continued victory reached day four at tick 32,487. The game reported
516,446 gameplay score samples and 86,563 effects samples. Its accelerated
lifecycle and campaign runs matched all 24 desktop BMPs.

The first native USB connection timed out because the listener test had
left a loopback address on the inactive interface. Removing the temporary
address restored the original configuration. The native USB guest joined
the desktop host, built a wall and retained ten planks in world `d25ca412`
after host reload. A second run with the Tekko and two desktop guests
retained world `778cd98b` and inventory digests `89d8dba8`, `cfdc63fc`
and `e818110a` after a server restart. Loopback was down and unaddressed
again after the tests.

The 21 native renderer captures matched the desktop build. The 180-frame
runs measured 18 ms median and 19 ms p95 at default detail, then 35 ms
median and 40 ms p95 at high detail. See [the ten scene and distance
measurements](measurements/tekko-1.6.1.csv). The separate native drill
test recorded 12,800 powered samples, three strikes and three breaks.
The drill and three copper survived the shoulder-camera walk and reload.

The complete Linux suite passed, including the 18-slot soak, interrupted
writes, inventory and vault checks, village projects, farming, fishing,
creatures, construction, audio variation and both render thread counts.
After cleanup the original Tekko save manifest matched exactly, and all
seven package checksums passed. The previous game was relaunched and its
new checkpoint was read. Its earlier checkpoints remained unchanged.

These runs verify game behavior and driver activity through automated
input. They cannot rate speaker fidelity or how the physical controls
feel. The four-minute movement run above used 1.6. The longer 1.6.1
soak used accelerated simulation. The tested multiplayer hardware was one
Tekko and a Linux desktop.

## Islands 1.7

Installed game SHA-256
`15eb52b71151979d7d4ba73d0ef38a9a6140e6b42d5c620456c0a8649c7560fc`.
The previous executable, playtest and manifest remain under `pre-1.7`.
Islands uses the existing save format and extends the numbered files to
slot 90. No migration is required.

### Preview and persistence checks

The [saved and empty pages](measurements/islands-1.7.png) came from the
library regression. It generated 18 worlds, allowed a Dusk Rush loss,
left a valid pending write in one slot and damaged the primary file of
another slot with a valid backup. The browser identified both recovery
states without promoting the pending file or replacing the active terrain.
The two library captures matched by SHA-256 on Tekko and desktop.

The same test retried in slot 19, copied across pages and filled all 90
slots. It checked the no-space result, protected the loss, and verified
that a save changed between selection and launch forces a refreshed
preview. It passed on the Tekko and under desktop AddressSanitizer and
UndefinedBehaviorSanitizer.

The 90-slot desktop simulation checked 2,238 save and reload cycles,
comparing complete state and a digest of the terrain each time. The
68 untimed runs each reached 108,000 ticks and the 22 Dusk Rush runs
reached the deadline. These are accelerated tests.

### Tekko One

The Games launcher started the installed binary with its usual profile.
Linux keyboard events opened Islands, turned to page three and started
an Expedition in slot 19. Building a plank at tick 1176 left 15 planks
and terrain digest `e0472f8e`. After leaving, reopening through Islands
and mining the plank, tick 1223 showed 16 planks and digest `1307645a`.
The title exited to the launcher. The run used KMSDRM, OpenGL ES 2 and
ALSA, and detected the GA36-MB pad.

A separate `--play` run with the local SDL event driver on the stock
display and audio drivers reopened all four modes. It verified loss,
retry, final beacon use, victory, continued play and flight. From slot
eight, Find Empty selected ten and the next page reached 19. The game
created a Haven there, saved at tick 1135, reopened via Islands and
saved again at tick 1172. All 24 lifecycle and Expedition captures
matched desktop by SHA-256. A native USB guest built a wall, and the
Linux host reopened world `d25ca412` with ten guest planks.

After removing the temporary profiles, the complete original Lumenwild
save directory matched its earlier checksums. All seven package files
verified on the device. The previous game was relaunched and read the
new checkpoint. These checks used automated inputs on one Tekko.
They do not measure speaker fidelity or physical button feel.

## Starry Courts 1.8

December 14, 2026. This pass used local builds, temporary profiles and
the Tekko executable under QEMU. There was no Tekko on USB or serial.
Nothing was installed and no console profile was opened. The [1.7
device record](#tekko-one) above is the most recent native test. Use
the [console checklist](REVIEW.md#persistence-and-release-checks) for
physical acceptance.

### Controller, damage and feedback

[The encounter](measurements/duel-1.8.mp4) runs the normal SDL play
loop with a virtual controller. The prepared night scene places two
wisps on a clear path, sets the player to four HP and puts a vault
near camp. After launch, the test driver uses input events and the
controller axes. It reads the resulting state to verify each action.
[These frames](measurements/return-1.8.png) show the encounter and the
separate training result.

* The controller page read both sticks and R2. Holding R2 took the first
  wisp from 3 to 2 to 1 to 0 HP. The player earned 20 score, two
  sunstone and a berry. There were three swing cues and three hit cues.
  A second wisp dropped the player's health from 4 to 2 to 0. Two hurt
  cues fired. The presentation callback saw the player remain at the
  defeat point for at least 1.6 seconds before it pressed A.
* `LW_TAP_TEST=1` in `dueltest` set and released the virtual trigger
  before the game loop could poll its value. R2, D-pad Right and R2
  each landed one hit. The test waited past recovery after the first
  two taps to catch extra strikes. A short L2 press opened the vault.
  This passed at both desktop refresh settings and under ARM emulation.
  The ARM run registered impacts on ticks 7,431, 7,444 and 7,458.
  Holding R2 in the same scene hit on ticks 7,431, 7,441 and 7,451.
* The score penalty was 20. Both sunstone stayed in the pack through
  respawn and reload. Select and X tracked the fall at X75 Y18 Z64.
  L2 opened the vault at camp without consuming a plank. Both the full
  and half-rate desktop runs completed the same sequence. Separate
  checks covered a partly full pack, a full pack, a saved defeat, a
  personal pin, an independent guest fall, clearing the marker and a
  subsequent death by hunger.
* Additional tests checked missed swings, a drill finish, knockback,
  simultaneous final hits with one reward, a target beyond strike range,
  the recovery period above a plank, blocked glass and closed doors,
  open doors, protecting traders and the three-wave ring. The ring
  tests included success, defeat, cover, mining, retry and exit without
  changing an island.
* [The full practice run](measurements/practice-1.8.mp4) starts at the
  title. A temporary desktop driver read the state each tick and used
  a virtual pad at default sensitivity. X opened the ring, L2 placed
  cover and R2 reclaimed it. The driver aimed with the right stick
  and adjusted distance with the left. It held each target until it
  fell. All 18 strikes landed, the result appeared at tick 376 with
  full HP and B returned to the title without a save. A separate ARM
  build of the driver repeated that result at tick 376 under QEMU
  with recording disabled. A desktop run that kept switching to the
  nearest target took three hits and finished at tick 476. The driver
  used exact target locations, so human play times will vary.
* [The movement clip](measurements/motion-1.8.mp4) starts after a
  scripted cave walk and drill craft. The live input sequence mined
  three separate copper blocks, used Recall, walked, changed view and
  jumped. The test counted three strikes and three breaks, saved and
  verified the reloaded position.
* For these desktop videos only, a temporary copy of `src/record.h`
  used `RATE = 60`. The fight and movement tests used `LW_CAPTURE=1`.
  The practice driver started recording at the title with a 30-second
  buffer. The recorder samples the framebuffer against the audio
  clock. Frames can repeat when a pose holds or a menu is open.
  The videos use nearest-neighbor scaling
  from 320 × 240 to 640 × 480 and 22,050 Hz mono AAC. The 10.8-second
  fight source had 238,507 signed samples with a peak of 25,762.
  The 11-second movement source had 242,550 samples with a peak of
  20,930. The 18.97-second practice source had 418,215 samples and
  a peak of 24,449. None of the PCM captures clipped. The capture
  rate is independent of the handheld display.

The isolated [sound tests](src/AUDIO.md#fighting-and-taking-damage-in-18)
turned off music, rendered one second per cue, required different
waveforms, checked that the same event did not queue twice and tested
mute. Active samples have absolute amplitude above 100.

| Cue | Active samples | Peak amplitude out of 32,767 |
| --- | ---: | ---: |
| Swing | 3,304 | 9,431 |
| Hit | 6,102 | 12,639 |
| Finishing hit | 5,304 | 14,094 |
| Hurt | 12,187 | 24,728 |
| Defeat | 14,777 | 20,229 |

### Campaign, contacts and storage

The Expedition script earned the drill, core, vault, three seals, dawn,
six deeds and flight. It finished at tick 4,811 with score 827 and
zero deaths. The extended route earned the last court, used all four
travel destinations, equipped earned outfits and reopened the island.
Dusk Rush covered expiry, retention of the result, same-seed retry in a
different slot, victory and continued play beyond the deadline.

* `courttest 4096` ran the four roads, all four trials and all four
  parcel trails in Haven on 4,096 seeded generations plus regression
  cases 924251 and 667038. Movement and use were scripted. Recall
  returned the explorer to camp between routes.
* `partytest 1024 0` checked initial positions for four players.
  `partytest 96 28000` then checked 2,688,000 simulated ticks across
  all four modes. Each tick checked state bounds and live actors
  against terrain and other bodies. Additional fixtures covered
  roofs, windows, door closure, ladders, water entry while guarding a
  ledge, early and late jumps, no second midair jump, blocked arrivals
  and a removed cot. Trials cover many seeds and controlled inputs.
  They cannot prove every possible player construction is navigable.
* The route checks also covered taking notes out of order at Echo,
  restoring a partially lit sequence, refusing to fill the Pearl pool
  before the dive and refusing to travel to an occupied platform.
  The side quests tested repeated rewards, inventory capacity, Cinder,
  cave moths, fishing, Fern, farming and changing market offers.
* The 90-slot run performed 2,238 durable checkpoints and reloads.
  Recovery tests included a truncated file, backup, a valid pending
  write, a blocked archive path, concurrent changes during a write,
  failed storage and retry, a busy slot and a changed preview. A full
  library kept the last Dusk Rush result.
* Two existing 1.7 test saves from immediately before the deadline
  and before beacon use were copied to a disposable profile. Both
  opened through `--play` and advanced from LWN6 to LWN7. The originals
  matched the new `.pre18-030ae3c8` and `.pre18-4c0a8bdc` archives
  byte for byte. The retry, win, flight and slot 19 reopen passed.
  The one-time archive is in addition to the rotating backup.

### Co-op and disconnects

The graphical host and a guest built the same six-block wall and agreed
on world digest `5f49d79a`, with ten guest planks. After the guest left,
the host reopened that world and confirmed the same counts. This also
passed with two instances of the extracted ARM executable under QEMU.
The guest used the packaged ARM tether through a pseudo-terminal to
the Linux bridge. The host used the in-game Host Co-op path. All four
processes exited cleanly. Only the host wrote an island.

An additional mixed run exposed a departure race. A guest exiting with
an unread state update sometimes reset its loopback connection. The
tether reported exit code 7 after the edits had succeeded. An isolated
socket test reproduced the failure. A departing client now signals
end of output and drains incoming bytes for at most 180 ms. The test
passes and the relay still reports genuine write failures.

Ten consecutive mixed runs then passed with an ARM guest, two
ARM cable helpers, a desktop server and two other guests. Each round
used one direct link and two independent serial pseudo-terminals.
Guests agreed on eight edits including a wall and music box and kept
three distinct inventories after server restart. The duplicate join
was refused. A separate test covered input edges that arrive together
and neutral commands after a 250 ms interruption. This validates
the protocol and exit sequence. Actual USB throughput, plug removal
and a second physical Tekko remain unmeasured.

### Rendering and pacing

The same virtual-controller encounter presented 508 frames over
8,449 ms at full rate and 254 over 8,434 ms at half rate. Counting
intervals between frames gives 60.01 and 30.00 fps with the SDL dummy
driver. Both observed the same HP changes and the same three impacts
and two hurt sounds. These numbers check the scheduler on a synthetic
60 Hz display. They do not predict Tekko performance.

Four desktop runs with the practice driver, without recording, all
finished at tick 376 with 18 hits and full health. Each run logged
16 consecutive full seconds of play at the requested presentation rate
after the title transition. All used default aim sensitivity.

| View | Terrain | Range | Threads | Camera motion | Frames per second |
| --- | --- | ---: | ---: | --- | ---: |
| First person | 160 × 120 | 24 | 2 | Smooth | 60 |
| First person | 160 × 120 | 36 | 2 | Smooth | 30 |
| Shoulder | 320 × 240 | 56 | 2 | Smooth | 30 |
| Shoulder | 320 × 240 | 56 | 1 | Direct | 60 |

[The desktop comparison](measurements/desktop-1.8.csv) uses the same
`src/frametest.c` in 1.7 at `261ef3a` and this 1.8 source. GCC 16.2.1,
SDL 2.32.74, Linux on a Ryzen 5 7535HS, CPUs 6 and 8, two terrain
threads, range 36, 160 × 120. Each of four paired passes alternated
build order. Each scene ran 12 warmups followed by eight revolutions
of 60 headings. That is 30,720 timed frames in all. The table shows
the median of the four run medians and the median of the four p95
values in milliseconds. The mean row weights all scenes equally.
These times cover drawing only. They exclude presentation, game
simulation, sound and save I/O.

| Scene | 1.7 median | 1.7 p95 | 1.8 median | 1.8 p95 |
| --- | ---: | ---: | ---: | ---: |
| Camp | 0.6237 | 0.7870 | 0.5832 | 0.7521 |
| Water | 0.4710 | 0.6045 | 0.4187 | 0.5498 |
| Mountain | 0.8171 | 0.9389 | 0.7947 | 0.9331 |
| Cave | 0.4763 | 0.6128 | 0.4323 | 0.5679 |
| Night | 0.6722 | 0.7963 | 0.6103 | 0.7712 |
| Village, shoulder | 0.6944 | 0.8616 | 0.7561 | 1.0089 |
| Dive | 0.5940 | 0.7386 | 0.4888 | 0.6139 |
| Storm, shoulder | 0.7936 | 0.8759 | 0.8204 | 0.9525 |
| Mean | 0.6428 | 0.7769 | 0.6131 | 0.7687 |

The six first-person medians decreased. The village and storm shoulder
medians increased by about 9% and 3%. The longer p95 times in both
make these priority scenes for hardware testing. Grouping distant
skyline samples and a separate triangle bounds experiment gave little
consistent benefit, so neither was included. A ray check compared
2.4 million rays across five seeds and terrain edits with full tracing.

On the [earlier 1.6.1 route](measurements/tekko-1.6.1.csv), native
median intervals were around 18.14 ms, with mean paint times between
9.621 and 12.923 ms. That five-scene route did not cover the new
shoulder cases. The 1.8 verifier includes the two shoulder views and
a dive, measures 24 and 36 blocks, and reports separate p95 and peak
paint cost alongside presentation intervals. Start at low detail and
compare the two distances before selecting half rate. The measured
panel budgets about 18.14 ms at full rate or 36.28 ms at half rate.

### Build and reproduction

Run from the repository root. The extended seed and actor tests use
the test binaries built by the first command. All profiles must be
disposable.

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy sh src/test.sh
cd src
./build/courttest 4096
./build/partytest 1024 0
./build/partytest 96 28000
cc -O3 -std=c11 -Wall -Wextra -Werror $(pkg-config --cflags sdl2) \
  frametest.c $(pkg-config --libs sdl2) -lm -o build/frametest
./build/frametest 8
```

AddressSanitizer and UndefinedBehaviorSanitizer passed on the desktop
gameplay and controller tests with leak detection disabled. Additional
sanitizer runs covered 256 generated court routes plus two regression
cases and 264,000 four-player simulation ticks.

`bash launcher/package.sh` uses the local private toolchain, SDL headers
and SDK. The ARMv7 hard-float target uses `/lib/ld-linux-armhf.so.3`,
SDL2, libm and libc. The launcher check rendered seven 640 × 480 screens.
The ZIP contains the [transfer guide](launcher/TEKKO.md), seven managed
files and their checksum manifest. All seven checksums, executable
permissions and shell syntax passed after extraction.

* ZIP `Lumenwild-1.8-Tekko.zip` SHA-256
  `e311a0afa33c79bdad195a02cbff38f810063140d5ad80ff59224ee30c87200d`
* ARM game SHA-256
  `42ef741a3517202289b645a7f913a7f820e0c9ef6364b8b9819bb5f49f143aa1`

The extracted executable ran `--expedition`, `--lifecycle`, `--panels`
and `--verify` under QEMU user mode with Cortex-A7 selected, ARM
SDL 2.32.10 and dummy audio and video. Separate ARM builds of
`polishtest` and `dueltest` exercised the new UI, controller and audio
paths. All 51 BMPs from the packaged executable and 47 more from ARM
`polishtest` matched the clean desktop run byte for byte.

The clean desktop suite completed with 198 PASS lines. Single-thread
and two-thread rendering produced 21 identical captures and each
completed all 16 scene and range combinations. A second desktop build
of the game, host and tether matched the clean binaries byte for byte.
Emulation cannot establish physical control labels, speaker volume,
latency, heat or battery life. Upgrade the host and guests together for
wire revision 22.

## Tekko One and Native Sync 1.9

### Display and controls

The GA36-MB A23 Panel 2 ran the game through the stock supervisor,
KMSDRM, GLES2 and ALSA. SDL rounded the rate to 56 Hz. Consecutive
display scans took about 18.14 ms, or 55.13 Hz. A trial 30 fps timer
caused alternating one- and two-scan frames. Forcing double buffering
also slowed the storm scene to 27.64 fps in the native mode. Both
experiments were removed. Native Sync uses VSync. Half Sync spaces
frames across two refreshes, using scan timing if available. The
simulation advances at 30 ticks per second in either mode.

[Final on-device samples](measurements/pacing-1.9.csv) cover 810
presents. The last column counts frames lasting the requested number
of scans. These are short runs of scripted views.

| Scene | Sync | Mean fps | On time |
| --- | --- | ---: | ---: |
| Camp | Native | 54.83 | 179/180 |
| Storm | Native | 54.52 | 178/180 |
| Ridge | Native | 52.23 | 170/180 |
| Camp | Half | 27.57 | 88/90 |
| Storm | Half | 27.56 | 86/90 |
| Ridge | Half | 27.56 | 84/90 |

The [1.8 hardware route](measurements/tekko-1.8.csv) reached 17,960
KiB peak RSS. The two terrain detail levels achieved about 55 and
26 fps respectively in the separate 180-frame check. All 21 1.8
device captures matched desktop. Keep standard detail as the default.

The gamepad reported L2 and R2 as SDL triggers backed by buttons 6
and 7. The observed resting sticks fell inside the dead zone. For
repeatable input the hardware test supplied SDL events to the game
in a private test process. The 1.8 practice run completed three
waves with 18 hits. In 1.9, brief R2, D-pad Right and R2 presses
reduced a wisp from three HP to zero and awarded two sunstone and
20 score. The player took two hits, reached the defeat screen,
respawned with A, followed Last Fall and used L2 at a vault. The
encounter presented 462 frames in 8,428 ms. The mixer produced both
score and effects. Physical button feel, audibility, sustained battery
use, heat and a second handheld still need human playtesting.

### Storage and deployment

Backed up the installed game, profile and 512 MiB player partition.
A read-only check of the image found a dirty FAT volume, one orphaned
cluster and an inconsistent 67-byte imgui.ini. A repair trial on a
copy recovered the original contents. With the launcher stopped and
the volume unmounted, the same repair produced the expected image.
Restored and verified the file. The final offline check passed with
731 files and 29,214 clusters. All 393 game files and 13 profile files
matched before updating. The system clock and RTC were corrected.
The OS, partition layout and launcher were left in place.

The update retained the previous game files for rollback. The packaged
1.9 game opened to the title on the real profile, detected the pad,
audio and native sync, then returned to the launcher with exit status
zero. All 13 profile files still matched. On private copies, nine saves
and two backups loaded, preserved player state, terrain and time, and
retained byte-identical originals upon migration. Format 7 remains
current. Use matching wire revision 23 for co-op.

* ZIP SHA-256 `e74da45f3b59a5c206646e0cb167fb076fc197d08176df7331223aa9df22dc38`
* ARM game SHA-256 `a9f3f0cb79ecb034a9e8baa8e770a5685b9a7b1b84719dba90b19cce75a518e0`

The clean desktop suite produced 201 PASS lines. Both terrain thread
modes agreed on 21 scenes and completed all 16 route combinations.
The 1.9 ARM executable under QEMU matched all 21 reference BMPs byte
for byte. A separate desktop test supplied a simulated LCD brightness
file, checked the save on blanking, discarded inputs while dark, resumed
audio on wake and required A to continue. The following idle stretch
paused after 1,347 ticks of the observed 45-second interval.

## Sky Trails 2.0

### Native display, before and after the terrain change

Two temporary builds ran through the stock Tekko launcher with an open
ALSA device and muted mix. Each scene turns through 360 degrees at
standard detail, range 36, with 180 measured native presents after
warm-up. The last scene also moves the camera around a 20-block radius.
Both builds returned to the launcher with exit status zero and preserved
every profile file. The [baseline](measurements/native-before-2.0.csv)
uses the 1.9 source. The [optimized run](measurements/native-after-2.0.csv)
uses the same views and timing code. These measure terrain and the
regular HUD. The flight views here have no race gates.

| View | Baseline fps | Optimized fps | Mean draw time in ms, before → after | Extra scans, before → after |
| --- | ---: | ---: | ---: | ---: |
| Camp | 55.13 | 54.83 | 11.23 → 10.08 | 0 → 1 |
| Storm | 54.84 | 55.13 | 15.03 → 13.90 | 1 → 0 |
| Ridge | 52.23 | 55.13 | 16.52 → 11.91 | 10 → 0 |
| Flight | 49.95 | 55.11 | 17.84 → 10.54 | 18 → 0 |
| Moving pass | 50.39 | 55.13 | 17.78 → 11.03 | 17 → 0 |

The new renderer bounds visible terrain in eight directions. For high
views it skips the part of each descending ray above all possible
surfaces. It advances the original grid crossings with the same series
of additions, preserving face selection at an edge. A separate ground
path avoids the extra checks. Inlining the grid traversal eliminated the
storm regression seen with the first two trial builds. The shorter draw
times leave more room for controls, audio and saves. These short runs
do not guarantee that every frame in a longer game will hit its deadline.

### Glowdeep and occlusion

On desktop and in ARM emulation, 3,686,400 terrain rays agreed exactly
on block, adjacent cell, face and distance with a full traversal. The
samples include nearly parallel rays, glass edits, corners, the map
edge and seven view distances. Twelve generated islands completed the
guided mine trip using normal movement, look, attack and crafting.
Each mined nine deposits, made the drill and core, then walked out
without a death. Additional checks removed a deposit, walled off an arm
with glass, removed and replaced stair supports, checked pinned recipes
and opened an older island's surface atlas. All eleven ARM captures
matched desktop byte for byte.

### Flight, title shortcuts and records

The four timed routes completed with and without height assist, followed
by the 15-gate Keeper Circuit on a saved Creative island. Every route
finished in order with zero obstacle contacts under scripted steering.
Separate checks covered rim misses, glass, the height limit, timeout,
blocked routes, pause, exit, retry and a save followed by reentry at the
finish position. The test compared inventory before and after the lap.

The same tests ran on Linux and with Cortex-A7 emulation. Both wrote the
same 18 KiB replay file, including all split times and sampled positions.
Of 44 flight images, 38 matched byte for byte. The six others differed
in 1, 1, 20, 13, 80 and 3 pixels of 76,800. GCC at both -O0 and -O3
produced identical images. Timings and collision outcomes agreed across
architectures. The tests also exercised a bad checksum, invalid splits,
out-of-bounds samples, a failed write and a successful retry.

On the Tekko, an SDL event test ran in the stock supervisor using a
disposable profile. The driver sent normalized inputs in the game
process. This exercises event handling and the mixer, without measuring
the physical switch or the speaker. Native Sync was on at 55.13 Hz.
The timed window ran from the first moving frame to the finish card.

| Lantern Loop | Frames | Elapsed | Mean fps | Result |
| --- | ---: | ---: | ---: | --- |
| First lap | 594 | 10.810 s | 54.95 | Best saved at 325 ticks |
| Replay kite, longer brake | 618 | 11.209 s | 55.13 | Best unchanged |

Both laps held R2 across the results. On return to the course map the
game waited for release. ALSA opened and the mix included effects and
music. All 90 test slots stayed empty. The game returned to the launcher
with exit code zero. The live profile matched its pre-test checksums.
The [15-second recording](measurements/sky-trails-2.0.mp4) is from
desktop SDL with the same steering inputs, at 15 captured frames per
second. Use the table above for display timings.

Desktop and ARM tests also opened and cancelled the new-island preview,
checked recent-island selection, switched between independent recipe
pins and destinations, protected a pending write and ignored damaged
or out-of-range notebook entries.

### Building and material selection

On two newly generated Haven islands, the workshop test gathered cedar
and used the plan and crafting menus. It climbed the four-rung lookout
and reopened the world on the platform. It extended the original jetty
with a Light Pier, verified 15 intact water cells, caught a sunfin and
reopened that save with the fish and pier intact. All 11 screen captures
matched between desktop and ARM emulation.

A separate flat test site covered each of the 22 plans in four rotations.
The test withheld each required material in turn and placed a second
player and a grazer in the footprint. Failed attempts left the terrain
unchanged. Successful commands matched each cell and used the exact
displayed stock. Picking covered existing and depleted belt slots,
front glass, NPCs, a protected hearth, a missing recipe and crew rally.

Wire revision 24 carries the quarter turn with the use edge, including
a release that arrives before the next tick. Four simultaneous lookouts
at different orientations applied 100 edits on the host. The receiving
world matched after both stream delivery and save recovery. The island
format remains 7.

### Village requests and movement

The village test followed Pip's parcel trail in the menu, traded for
sand, mined stone and took the east road. From Ivy's and Kio's requests
it opened the corresponding recipes, crafted supplies and returned to
the same offers. Both rewards, the two trust levels earned in the east
and the tracked request survived a save and resume. Changing the offer
while the recipe was open required a fresh selection. All five animated
portraits left simulation state unchanged. The 14 screen captures were
identical on desktop and in Cortex-A7 emulation.

All four walking residents navigated around a grazer. With side paths
blocked, each stopped at a closed door, crossed after it opened and
stayed back when a floor block was removed. The test checked collisions
and step length on every move.

### Release checks on Tekko One

On the GA36-MB A23 Panel 2, the [final timing run](measurements/pacing-2.0.csv)
used the five turning views above, with 180 native frames and 90
half-rate frames per view. The panel reported 898 one-scan and two
two-scan frames at Native Sync. Half Sync stayed at two scans for
all 450 frames. These results cover short scripted runs.

| View | Native fps | One scan | Half fps | Two scans |
| --- | ---: | ---: | ---: | ---: |
| Camp | 54.83 | 179/180 | 27.56 | 90/90 |
| Storm | 54.83 | 179/180 | 27.57 | 90/90 |
| Ridge | 55.13 | 180/180 | 27.56 | 90/90 |
| Flight | 55.13 | 180/180 | 27.62 | 90/90 |
| Moving pass | 55.13 | 180/180 | 27.56 | 90/90 |

The packaged game completed [16 scene and distance combinations](measurements/tekko-2.0.csv).
At range 36 the 95th percentile draw time was 14.60 ms in the village and
15.88 ms in a storm. Peak process RSS was 18,216 KiB. The separate detail
check took 3.264 seconds at standard detail and 6.209 seconds at high
detail for 180 frames each. All 21 images from the game matched desktop
and ARM emulation. The village and workshop tests on hardware also
matched all 14 and 11 desktop images respectively.

The following checks used in-process SDL inputs with the stock supervisor,
KMSDRM, GLES2, GA36-MB Gamepad and ALSA. The mixer measured sound output.
Physical trigger travel, speaker balance, extended battery life and a
second physical unit remain hands-on checks.

* Holding R2 removed one HP at ticks 7431, 7441 and 7451. In a separate
  run each quick squeeze ended before the next poll. R2, D-pad Right
  and R2 still dealt three hits. Both runs awarded two sunstone and
  20 score, took two incoming hits, showed the defeat screen, respawned
  on A and reopened a vault with L2. The encounters ran at 54.90 and
  55.07 fps. Practice completed three waves with 18 hits and no save.
* The previous solo controller test expected a crew rally after R3.
  The failed test's snapshot reopened with all six wall blocks and the
  correct inventory. The revised test changed to dirt, matched planks
  with R3, mined the center of the wall, rebuilt it and verified the
  saved belt, stock and wall. A separate check verified the online
  rally's location and countdown. The drill test captured three hits,
  three breaks, 12,800 motor samples and all three copper after reload.
* A fresh Lantern Loop run took 594 frames in 10.802 seconds. The replay
  took 617 frames in 11.192 seconds. The 325-tick best survived, with
  every island slot still free.
* The ARM game's life cycle check tested the three untimed modes, the
  timed loss and retry, a victory and a new day after reopening. All
  27 resulting images, island files, backups and preferences matched
  Cortex-A7 emulation byte for byte.

The seven managed files, checksum list, field guide and desktop game
were rebuilt from the Git tree at `2347384` with the same local SDK and
build tools. Their contents matched the release. The ZIP timestamp
metadata can differ between builds.

* ZIP SHA-256 `4e0b734580b3a7ae54db668c9631732de863764bcbe89d28cd01cdf1ea15346e`
* ARM game SHA-256 `680ff70485e9e176e267f72ca43136cd79d184f54ffa179257d971bebf6f54e5`
* Managed manifest SHA-256 `9b36abfc0a5e76e6b33291527987af04918b1e5c440fd1e833204772614e2b96`

### Desktop, save compatibility and installation

The final desktop run produced 220 PASS lines. All steps of
`src/test.sh` ran in order in five segments on the same checksummed
source snapshot with one disposable test directory. Both terrain
thread modes matched the 21 Tekko captures. The test opened all 90
slots, checked 2,238 durable checkpoints, handled a failed write and
recovered from damaged files. The simulated dark panel paused within
one tick. The idle pause arrived after 1,347 ticks. Three guests,
including two simulated serial connections, agreed on world edits and
retained their inventories. A separate SDL host and guest built together.

AddressSanitizer and UndefinedBehaviorSanitizer checks passed for
flight, plans, village trades and paths, bookmarks, mining, simultaneous
edits, movement, controller building and live drill audio.

On private copies of both the earlier and updated profiles, all nine
islands and two fallback saves per profile passed the load and rewrite
checks. Legacy files retained exact migration copies. The current
format reopened without a second migration. Start and A resumed the
most recent island. R1 previewed a free slot without writing a file.

The Tekko installation preserved the 1.9 files under `pre-2.0`. Only
`lumenwild`, `playtest` and `SHA256SUMS` changed in the live game folder.
The installer verified all seven managed files in both versions. A
separate trial on a local copy forced a failure after the first rename
and restored the complete old set. It also rejected a corrupt update,
an unexpected old manifest entry and a simulated active application.

The installed game started through `launch.sh play` from the idle
launcher, using the regular player profile. It reported version 2.0,
GA36-MB Gamepad, an open ALSA device and 55.13 Hz Native Sync. The test
stayed on the title and requested a normal supervisor stop. The game
exited with status zero and the launcher returned. The pre-install
and post-exit profile checksums agreed. The temporary test files were
removed from the device.

## Starfall 3.1 · Charms and save upgrades

An engineering build on the connected GA36-MB A23 Panel 2 used the
normal appctl player, ALSA, KMSDRM and OpenGL ES presentation. The
gamepad was open. Test inputs were supplied in SDL, inside this test
process only. The test selected practice from the title and changed
charms with the shoulders. It steered, placed and removed cover, cleared
all six wisps and returned to the launcher. Each run checked the same 15
profile files before and after. Temporary profiles were in RAM. The
test build still printed 3.0 before the title version bump.

| Charm | Wisp hits | Fight ticks | FPS during fight | Intervals over 1.5 refresh periods |
| --- | ---: | ---: | ---: | ---: |
| Gale Bell | 12 | 372 | 55.14 | 0 / 681 |
| Star Rod | 12 | 361 | 55.05 | 4 / 660 |
| Tide Ward | 18 | 376 | 55.13 | 2 / 688 |

These measurements span successive game-loop callbacks immediately after
presentation. They include the wave countdowns. They measure short play
sessions on a panel reported at 55.13 Hz. They cannot count physical
scanouts or test speaker sound by ear. The ward run avoided incoming
hits. The separate simulation test verified the ward taking a strike,
the next strike reaching the player, and the ward returning after 210 ticks.

The desktop and ARM emulation produced identical files, including 14
screenshots. A controlled 10-block spark test inserted glass or a
traveller after launch, fired again from behind an open door, restored
a network snapshot in flight and confirmed two hits and one reward.
A sweep test placed a wall behind one target and a window in front of
another. The front pair took damage, while a wisp behind glass and
another behind the explorer remained untouched.

The audio test rendered the six new synthesized cues through the game's
mono mixer, checked distinct sample hashes and peak limits, and confirmed
that mute queued no voices. The [Star Rod clip](measurements/star-rod-3.1.mp4)
uses the same scripted controls in desktop SDL. Its audio comes from
the game mixer. Video is sampled at 15 Hz and enlarged 2x.

The menu test constructed a charm after an autosave, reopened the
upgraded world and validated its pre31 archive against the previous
checksum. A conflicting archive blocked an upgrade of a 256-wide file
without replacing the primary. A second attempt with the obstruction
removed succeeded. Separate tests covered a failed background write,
a guest save request arriving during a write, joining while another
player holds a slot, partial updates on disconnect, cancellation,
rejoining, and keeping the final received world in a guest's local slot.

## Waygates 3.2

In disposable worlds, `buildertest` used regular Haven stock for its first
wall, including a save that finished during an undo. It exercised 28
plans in four directions with two undo and redo cycles each. Separate
cases covered an occupied floor, full pack, changed door, plant growth,
mined blocks, a recipe link, repeat placement and release. The six new
plans also passed `worktest` with each ingredient missing in turn.

`gatetest` built a first gate in Creative, linked two hilltop fixtures,
blocked exits, changed a frame while the map was open, checked a guest
request at the host, saved and reopened, expanded the island, then
assembled 23 frames in reverse order. The x86-64 and emulated ARM runs
produced 13 identical BMPs and matching files in their profiles. This
guest test calls the peer handler in process. It needs no physical link.

### Walking and holding materials

`contacttest` checks both signs of each axis at exact contact and at a
0.001-block overlap using all six body shapes. It also checks sliding,
a two-step corner, a low lintel, fast landing, shoulder contact at the
eastern village lamp, separation from a legacy overlap, camera easing
and animation phase wrap. The walk from the east crops to the vault
then passed as part of the Expedition playthrough.

`palmtest` renders 16 held items. The x86-64 and QEMU ARM profiles and
16 captures matched. On the connected Tekko, the same 200-draw harness
measured the cost of drawing the sleeve, held items and placement arcs.
The temporary programs exited to the launcher. All 15 existing profile
file digests matched before and after each test.

| Mean hand drawing time | Previous models | Textured blocks and new food models |
| --- | ---: | ---: |
| Standard detail | 1.055 ms | 1.088 ms |
| High detail | 3.204 ms | 3.280 ms |

This measures just the drawing call with a prepared depth buffer.
Whole-frame performance also depends on terrain, actors and display sync.

### Overnight camp

`resttest` used a crafted cot, an obstructed bed, a nearby wisp, lantern
protection and a 176-crop plot. It checked the shared and timed exclusions,
cancellation, exact food and health, prevented a solid crop inside an NPC,
waited for an autosave and reopened it. The extended-day case crossed
millisecond wrap in a wide Haven world. All four stills matched between
desktop and QEMU ARM after sampling the animation at the same clock time.

## Court Guardians 3.3

The story route in `hunttest.c` follows roads from camp, solves the four
seal trials, opens the guardian journal from both the map and the lamp,
then attacks and dodges using player commands. It checks all four wins,
first-clear score, saved times and per-player gear choices. With the
original Haven pack, the route needed 490, 570, 411 and 477 simulation
ticks respectively. The PC and QEMU ARM routes took exactly the same
number of ticks. Of 20 encounter stills, 19 matched byte for byte. One
2×2 patch of ice shading differed in the jumping shot. The release
verification scenes are a separate set.

`relictest.c` covers closed glass, open doors, material protection,
refused summons, hit limits, actual HP loss, guard, jump height, air,
last-chance protection, respawn, guest opt-in, disconnect, a separately
playable guest copy, rollback archives and a resumed warning. It passed
on desktop and QEMU ARM with identical saves and the same fall screen.
The route, fixture and mixer tests also passed with GCC AddressSanitizer
and UndefinedBehaviorSanitizer. Leak checking was disabled for that run.

### Timing on the Tekko One

The GA36-MB reported a 55.13 Hz mode. The table uses `guardpad.c` built
for Cortex-A7 with `-DLW_EVENT_PAD`. Each test solved one seal on a
disposable island, gave the explorer a drill and cloak, and saved at
the altar in Expedition. After launch, the driver used the game's SDL
input path. It squeezed R2 while the reticle was still on the lamp and
waited before applying right-stick input. The game returned to the
launcher and each save reopened with the correct relic. The two last
worlds were expanded to 256×256. The driver counted a long interval
above 1.5 display periods. A late frame can be followed by a shorter one.

| Guardian | Swing cues | Confirmed hits | Hurt cues | Mean FPS | Long / total | Peak ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Rime Stag | 38 | 38 | 0 | 55.06 | 1 / 688 | 36.24 |
| Chorus Owl | 40 | 40 | 0 | 55.13 | 0 / 727 | 24.72 |
| Tide Ray | 46 | 45 | 2 | 55.09 | 6 / 919 | 35.15 |
| Thorn King | 51 | 51 | 1 | 55.09 | 3 / 1,066 | 31.02 |

[Watch the desktop controller runs](measurements/guardians-3.3.mp4).
The 15 FPS clip contains the first fight and parts of the other three.
The sound is the software mix. The runs used scripted input. Two
physical players and the balance of the actual speaker remain untested.

### Installed game

The [native survey](measurements/tekko-3.3.csv) covered 16 combinations
of camera, scene and range. The median interval on each was 18.13–18.15
ms. The largest 95th percentile drawing time was 15.06 ms. Peak resident
memory on the survey was 18,548 KiB. All 21 release frames matched
desktop with one and two terrain threads, the ARM emulator and the
physical unit. The package SHA-256 was
`1af2fa3f45012680999ded663c05869d1d8bef979379849b9d03e892d61093a5`.

The update was rehearsed against the prior ZIP in temporary directories.
A failure after the first rename restored the previous files. An active
application, changed installation or damaged upload prevented the swap.
All seven files were verified both in the installed folder and the
retained `pre-3.3` rollback. The ordinary launcher entry opened 3.3,
reported the GA36-MB gamepad, running ALSA stream and native sync, and
returned to the launcher with status 0. All 15 files of the private
profile matched the verified pre-update backup.

## Field Lens 3.4

The GA36-MB Panel 2 ran the controller test on a temporary profile.
Scripted SDL input used both sticks, the shoulders, the shutter, journal,
album, portrait and resume. Time stayed paused during composition.
The Dawnjay scored 83 on device and desktop and the record survived
restart. The short moving-camera sample measured 55.13 FPS over 80
intervals, none longer than 1.5 scans. Its longest interval was 20.85 ms.
This was a scripted sample, not an all-scene frame-rate guarantee.

The release executable rendered 21 matching images with one and two
terrain threads on desktop and under ARM emulation. The journal tests
covered all twelve subjects, visibility at four zoom levels, upgrading
v7 and v10 files, the album limit, replacement, damaged photos and
copying a world. All 32 construction plans passed the four-orientation
and undo tests. The full long-duration soak was last run for 3.3.

The installed release and pre-3.4 rollback each passed seven file checks.
The normal launcher path opened the 3.4 title with ALSA, GA36-MB input,
two terrain threads and native 55.13 Hz sync. The process exited with
code 0 and the launcher resumed. All fifteen profile hashes matched
the pre-installation set. The package SHA-256 is
`51f77eca7c94f6bb3616c42079b550207e92c0479314be73bd0d74ffd880c1eb`.

## Cloud Harbors 3.5

### Play and saves

The [short controller recording](measurements/cloud-harbors-3.5.mp4)
shows the desktop SDL loop on two shores with in-game music and effects.
It uses scripted controller input, captured at 15 FPS. Run `portpad`
with `LW_CAPTURE=1` in a fresh profile for the original frames and mix.
The [course gallery](measurements/cloud-harbors-3.5.png) uses six images
from `porttest` at the console's internal resolution.

- `porttest` finished all six courses through ordinary Expedition
  movement with starting gear. The 24 BMPs and both island saves and
  their backups matched between x86-64 and QEMU ARM.
- `charttest` checks the ice routes from each available start. The
  expanded run with `LW_HARBOR_CHARTS=648` covered 1,944 courses and
  docks, including 324 full maze searches.
- `cloudtest` checks occupied airspace, pilot collisions, the return
  pad, rescued divers, two simultaneous skaters, copied guest progress
  and all three rewards. Cached ice and a fresh draw had identical
  color and depth across eight layouts, day and night, both detail
  settings, headlamps and a guest.
- All five village portraits, all seven chart choices at the initial
  camp, glass and crew obstruction, delayed trades and snack input
  passed. The combat input test landed three hits, took two, went
  through defeat, manual respawn and return, used a vault and saved.
- In private copies of the nine current islands and two backups, the
  new reader, background save, reopen, expansion into a free slot and
  rename passed. The home blocks, player positions, packs, vault and
  aimed block coordinates survived. The original profile stayed on
  the console. A separate stress run filled 90 slots and completed
  2,238 durable checkpoints. The serial bridge check used desktop
  pseudo-terminals. A pair of physical consoles remains untested.

### Tekko One GA36-MB, A23 Panel 2

[Display intervals](measurements/display-3.5.csv) came from `pacertest`
using KMSDRM, two terrain threads, native sync at 55.13 Hz, standard
detail and distance 36. Each row records the display sequence change
after a present. The four scripted runs had 4,678 one-scan intervals
and two two-scan intervals. The compact and expanded reference routes
had the score disabled. Harbor routes ran the full mixer with its
output silenced. Saves were in private RAM folders, so these timings
do not measure a slow SD card.

| Run | One scan | Two scans | Scenes |
|---|---:|---:|---|
| Harbors | 1,440 | 0 | Pilot, six courses, flyover |
| Harbors repeat | 1,439 | 1 | Same route, one late interval near the pilot |
| Compact | 900 | 0 | Camp, storm, ridge, flight and pass |
| Expanded | 899 | 1 | Two avatars, fen, glacier, channel and pass |

The [release verifier](measurements/tekko-3.5.csv) measured 16 combinations
of camera, lighting and distance, 60 frames each. At distance 36 the
95th percentile interval ranged from 18.32 to 19.02 ms. The longest
interval was 36.44 ms at camp. A separate 180-present sweep measured
median / p95 of 18 / 19 ms at standard detail and 31 / 36 ms at high
detail. All 21 release captures matched the desktop single-thread and
two-thread renders and QEMU ARM. `skytest` checked 8,110,080 rays
against the direct grid walk, plus map borders, glass, ladders, sector
ties and staged edits.

`cachetest` compared the writer against the contiguous encoder for
compact and expanded islands. Its 17-sample Tekko medians for the
expanded island were 28.06 ms for a full encoding, 2.72 ms for a
repeat and 2.71 ms for a one-page edit. Preparing the retained pages
from an opened snapshot took 5.13 ms. These numbers exclude disk I/O.
The saved bytes matched across runs spanning many pages and even the
worst-case uncompressible grid. A failed write kept the previous
checkpoint, retained the uncommitted changes and permitted a retry.

The on-device controller run used the actual GA36-MB input device and
scripted SDL events. It exercised L2 hold, restart, ice stick and D-pad,
return to dock, midair Windstep and reopen. The ice run took 11 seconds.
None of its 607 intervals exceeded 1.5 scans. ALSA mixed music and FX.

### Installation and recovery

The release sources are at `4ebc390`. The 3.5 ZIP SHA-256 is
`7d28c5e4b2d1c309d749a1bf4cbb0a34374b1077d0d4ac1c10baf6a24a242f2a`.
A rehearsal recovered after an interrupted file swap and rejected a
damaged upload, an unexpected version and an active application. The
Tekko installation retained the existing Game Library and an exact
pre-3.5 rollback. All seven files in both folders verified against their
manifests. The regular play entry opened 3.5 with KMSDRM, ALSA, two
terrain threads and the GA36-MB gamepad, then exited with code 0 and
returned to the launcher. All 15 profile files matched their pre-update
hashes. The temporary device test folders were removed.

## My Plans 3.6

Source `0f64c2c` produced the Tekko ZIP with SHA-256
`9caac764be8e4b9fc69e8f0c8866a6e628ea99197956feb80c05b2edb9ab1c33`.
The ARM executable hash is
`86f2841e7d993d5b833a1b31dc3eea41b3aeb7276b388c4361714d9c25f83969`.
The desktop regression run logged 307 passes across the main script and
its 36 separately run programs. This includes the 90-slot stress run
with 2,238 checkpoints. All 21 reference images matched between desktop
and QEMU ARM, including the comparison of one and two render threads.
The design fixtures also matched across both architectures. These are
software checks. The 3.5 panel timings above apply to that version.

[The desktop controller run](measurements/my-plans-3.6.mp4) starts in
a furnished Haven fixture with materials. It records a 60-block cabin,
names it, walks to another site, turns and mirrors the preview, widens
the view and holds L2. The test checks a single build, an exact refund
and redo, walks through the door, uses the vault and reloads the save.

The library tests cover both corner orders, all eight orientations,
hollow rooms with occupants, materials, bad files, stale selections,
writer contention and recovery from the other generation. A loopback
guest tried a stale aim and then built from a local plan with its own
materials. The saved structure persisted and the host library stayed
unchanged. This does not exercise a physical two-console connection.

## Tide Log 3.7

Source `1208d76` built the Tekko ZIP with SHA-256
`448eff98d3583231ddaa5e4ce3400c8fbcb64bf63995c24bb8658de836a60b20`.
The ARM executable hash is
`b675dabf984bf5c7a55b70436c849f950a46888a3809bfbca72590f8c1be0ab8`.
The ZIP includes the same Game Library, scripts and tether as 3.5.

[The controller run](measurements/tide-log-3.7.mp4) starts on a Haven
pier beside an empty glass tank. It follows the seed and tracking
prompts, holds and releases L2, lands two species, stocks the tank,
swaps the fish and attempts to mine the occupied glass. This 21-second
recording is from the desktop SDL build with the game mix.

The main script and its 38 separately run controller and system
programs logged 315 passes. The 90-slot stress run verified 2,238
durable checkpoints. The save tests covered same-tick deposits,
withdrawals, a full-basket swap, a player blocking a tank, interrupted
archives and a rejected packet leaving both terrain and state unchanged.
Tests also covered the three island ferries on each of the six charts,
a full basket of 99 older Sunfin and independent world copies. In a
separate rehearsal, nine earlier slots and two backups were checked on
disposable copies.

* All ten fishing images and 26 save and archive files were byte-identical
  on desktop and QEMU ARM. In each build, 48 views of the 16-tank wall
  had matching colors and depth with one and two render threads.
* The ARM lighting test compared 544,000 samples across zero to sixteen
  light sources. The sky test matched 8,110,080 rays to the direct walk,
  including wide camera projections, world edges and updates to glass.
* AddressSanitizer and UndefinedBehaviorSanitizer passed the fishing,
  controller, building and sky tests on desktop. Leak checks were off.

### Tekko One timing

The GA36MB ran a separate pacing build at native sync with two terrain
threads, 36-block range, standard detail, sound and music mixed into
a muted output buffer. The DRM counter measures actual display scans.
The 640 × 480 panel repeated at 55.13 Hz, about 18.14 ms per refresh.
Each row covers 180 intervals after warmup, with an autosave requested
during the run. Saves stayed on temporary storage. Paint includes
simulation, drawing and starting or polling the writer. It excludes
the wait to present.

[Frame measurements](measurements/display-3.7.csv) include the fishing
route, the gallery stress cases and three routes from the last release.
The first gallery recording was made during lighting work, before a
cleanup of the reel input guard. The other six runs use the final
release source. The last gallery run measured 15.26 ms at the median
for the 16-tank night view. Three frames out of 180 took two scans.

The original compact route delivered 900 one-scan intervals out of
900. Cloud Harbors delivered 1,439 of 1,440. Far Shores delivered 895
of 900, then 899 of 900 on repeat. The five longer intervals over the
frost island and channel in the first run did not recur there. The
repeat had a longer interval in the two-player view. This is simulated
crew activity on the handheld.

| Scene | Median paint ms | p95 paint ms | One scan | Two scans |
|---|---:|---:|---:|---:|
| Pier casts and catches | 10.61 | 14.06 | 180 | 0 |
| Home lagoon | 10.15 | 11.22 | 180 | 0 |
| Outer shoal | 8.86 | 10.25 | 180 | 0 |
| Sixteen aquariums | 14.23 | 15.72 | 178 | 2 |
| Coral pool | 8.64 | 9.82 | 180 | 0 |
| Sixty-block wide preview | 11.81 | 16.52 | 179 | 1 |
| Flight above the islands | 10.85 | 13.79 | 180 | 0 |

The Tide Log follows the game's 20 fps menu schedule. Treating its
intentional two- and three-scan intervals as missed gameplay frames
would misrepresent its cost. The wide preview was a dense 5 × 3 × 4
solid with both a full-screen close view and a reverse turn. Before
the changes to sky rays and the preview buffer, it missed 38 refreshes
in 180 intervals. With a wall of 16 tanks at night, splitting the work
and finding the nearest light four at a time reduced median work from
17.39 ms to 15.29 ms. Other builds, larger
view distances and higher detail can cost more.

The [release verifier](measurements/tekko-3.7.csv) recorded p95 from
18.26 to 18.99 ms in 16 scene and distance combinations. The longest
interval was 27.06 ms in the storm. A separate 180-present test gave
median / p95 of 18 / 19 ms at standard detail and 31 / 36 ms at high
detail. All 21 images from the physical handheld matched desktop in
one and two threads and the packaged ARM game under QEMU.

Both controller test programs ran on the Tekko through appctl using
scripted SDL events with the GA36-MB gamepad present. At the pier,
one of 336 intervals exceeded 1.5 frames. The bite prompt was present
for 43 frames. During the cabin test, none of the 104 intervals in the
wide view exceeded 1.5 frames. The build survived undo, redo, a walk
through the door, vault use and a save and reopen. Both runs captured
nonzero music and effects. The tests do not judge how physical buttons
feel or how the speaker sounds. No second console was connected.

The update rehearsal covered a successful installation, a corrupt
staged executable, unexpected old files, a running game and a forced
failure after the first move. The last case restored the old files.
The live upgrade from 3.5 replaced the game, test executable and checksum
list. All seven managed files and the seven in the rollback folder
passed checksums. An ordinary launch through the installed script
opened ALSA, found the GA36-MB gamepad, reported 55.13 Hz native sync
and returned from the title to the launcher with status 0. All 15
profile files retained their original checksums. Temporary console
test files were removed and the filesystem synced.

## Trail Friends 3.8

Tested release source `b2c62f61d6822134203c8afc626f33ee4f600ebe` with the local
`Lumenwild-3.8-Tekko.zip`. The archive SHA-256 is
`24c76bb91e0681110d761aea4f5b77edbd2469f406a48f2336c8abbee88bb587`.
The installed ARM game SHA-256 is
`93218a3a5e882a563d215641b077a5d94e6974f7e6a69b9093f398fbf9faa87e`.

The [desktop controller run](measurements/trail-friends-3.8.mp4)
begins at a wild grazer on Haven seed 1701. The first approach used
normal movement commands. It shows the care menu, renaming, a collar
change, search, treasure and tracking. The clip is sampled at 15 fps
with game audio. The [screenshots](measurements/trail-friends-3.8.png)
include a separate shelter run with the clock advanced to night and dawn.

### Regression and save checks

* The desktop suite recorded 328 passes across the main script and
  40 additional executables. It included the 90-slot stress run with
  2,238 checkpoints, corrupted saves, backup recovery, the story ending,
  deadline and retry, input replay, guest disconnect, building,
  combat, inventories and shared islands. Contact, mine guidance,
  companion simulation, companion controls, crew and builder tests
  passed with AddressSanitizer and UndefinedBehaviorSanitizer.
* A stair above the mine used to trap a returning player under a
  grazer's shoulder. The first 1,024-island check found 61 stuck
  climbs and four islands where the guide omitted the last sunstone.
  A wider check also found a grazer caught on a player's head while
  landing. The permanent route tests include all four sparse roost
  seeds, straddling an edge, a landing and a berry lure mid-descent.
  The contact test covers wild and staying grazers on both shoulders.
* Development sweeps on the corrected movement and mine code followed
  the guide on seeds 1–8192, mining nine deposits and making the drill
  and core on each island. All 8,192 returned without a death. A separate
  4,096-seed run followed both moth visits, drill, crystal, ascent and
  Pip trade. The regular glowmoth check also saves and reloads. A
  1,024-seed grazer run checked 3,072 starts, wandering, reachability
  and collisions on the way to camp.
* Sixteen-block scent recharge, slope and doorway checks, unreachable
  trails, full packs, reloading mid-search, rank rewards, the 3 × 3
  den, a hand-built shelter, three dawns of stored fleece, safe undo,
  wide-map expansion and an archived previous save all passed.
  A real desktop TCP guest adopted and named a companion, built a den,
  disconnected mid-search and rejoined. Taking the find in a separate
  copy left it on the host. All peers need wire revision 35.
* All 12 companion images matched on desktop, the GA36MB and ARM
  emulation. The three test saves matched byte for byte between the
  desktop and handheld. Under emulation two matched exactly. In one
  256-wide island the test's computed pitch differed by one float step
  (about 0.00000003 radians) and the checksum changed accordingly.
  All three environments loaded both files, verified the name, mat
  and gifts, and reached the same state after aligning the pitch and
  running 90 more ticks.

### Native Tekko One measurements

[Raw frame samples](measurements/display-3.8.csv) were recorded with
the DRM scan counter, standard detail, 36-block range, two terrain
threads, a wide world, audio mixing and autosave to temporary storage.
The measured display cadence is 55.13 Hz. Each scene covers 180
intervals after warmup. Paint includes simulation, effects and drawing,
and excludes the subsequent wait for presentation.

| Scene | Median paint ms | p95 paint ms | One scan | Two scans |
|---|---:|---:|---:|---:|
| Close encounter | 9.43 | 13.63 | 180 | 0 |
| Walking with a follower | 11.41 | 12.86 | 180 | 0 |
| Search and gold marker | 11.73 | 13.08 | 180 | 0 |
| Three neighboring dens | 11.45 | 12.57 | 180 | 0 |
| Sleeping grazers | 12.49 | 13.74 | 180 | 0 |
| Two unreachable followers | 11.89 | 13.79 | 178 | 2 |
| High flight | 10.82 | 13.84 | 179 | 1 |
| Wide 60-block plan | 11.56 | 16.56 | 178 | 2 |
| Sixteen aquariums at night | 15.38 | 17.54 | 177 | 3 |

The first seven scenes gave 1,257 of 1,260 single-scan intervals.
Repeating them gave 1,259 of 1,260, with one extra scan at night.
The fishing and building route recorded 1,257 of 1,260. The separate
gallery stress run gave 1,433 of 1,440. Across those four runs,
5,206 of 5,220 gameplay intervals took one scan and 14 took two.
The care menu and Tide Log run at 20 fps and are reported separately
in the CSV. Menus and higher graphics settings have different budgets.

The [packaged release check](measurements/tekko-3.8.csv) matched all
21 desktop reference images on the device, with one and two desktop
terrain threads and in ARM emulation. Across 16 scene and distance
pairs, p95 presentation intervals ranged from 18.26 to 18.87 ms.
Peak resident memory reached 22,504 KiB. In a separate 180-frame
sample, standard detail measured 18 ms median, 19 ms p95 and 21 ms
peak. High detail measured 31 ms median, 36 ms p95 and 50 ms peak.

Three handheld controller replays used the game's SDL events with
the GA36-MB gamepad detected. No interval exceeded 1.5 frame times
in 396 measured companion gameplay intervals, 104 wide building
intervals or 336 fishing intervals. The tests verified the saved
name, collar and first two copper, held triggers, a restored cabin,
vault, aquarium, game music and effects. Physical button feel and
speaker quality need listening and play on the unit. No second
console was attached.

The update rehearsal rejected damaged staging, an unexpected prior
manifest and an active game. A forced failure after moving the first
executable restored the previous files. The live update from 3.7
replaced the two binaries and manifest. The seven managed files and
seven rollback copies passed checksums. Launching through the installed
script opened KMSDRM, GLES2 and ALSA, recognized the GA36-MB controller,
used native 55.13 Hz sync and returned to the launcher with status 0.
All 15 profile checksums stayed unchanged. Temporary test files were
removed and the device storage synced.

## Outings 3.9

Tested release source `0447acd2d2972bc92fc6b12da48a46da20779db8` with the local
`Lumenwild-3.9-Tekko.zip`. The archive SHA-256 is
`744abd60a0877765daeddd21f3e51889ee0bac8a592537d8df73fb70ca34e217`.
The installed ARM game's SHA-256 is
`1426c8f021fd813000cb3547863efa0c02aba2e10454dd0c90e79317bc5402db`.

The [42-second desktop run](measurements/outings-3.9.mp4) uses
the game's controller events, sampled at 15 fps with game audio.
The angler starts with two stamps and supplies for the tent. An
independent [album run](measurements/outings-3.9.png) starts fresh.

### From an empty slot to eight stamps

* In Haven on seed 1701, the guide took a new character from the
  boardwalk through a first catch, both moths, building a vault,
  lost mail, the canal, photography, a companion's first dig and
  the three seals to restored dawn. The test used regular player
  commands and the starting pack, with no gifts of extra materials.
  It took 16,676 simulation ticks with no deaths. Saving in the mine,
  returning to the surface, reopening after dawn and checking the
  wrist and pack crests passed. The island stayed at format 15.
* Separate fixtures spent exact supplies on the tent and the spire.
  They tested rest, a dry return point, the walk out through the door,
  ladder ascent, the clock, saving on the observation deck and climbing
  down without harm. The placement suite compared 4,096 sites, including
  a missing foundation, an overhang and occupants inside a hollow room.
  It also checked rotation and costs for all 35 stock plans.
* A longer development sweep followed the moth guide in fresh Haven
  worlds on seeds 1–65,536. The starting delay varied over
  341 ticks, selected the berry shortcut, fed both moths and walked
  back up the stairs. All returned successfully. The permanent tests
  include the 13 previously blocked approaches, a second grazer
  obstructing a sidestep and a landing on an animal under a low roof.
* In desktop TCP play the host refused an early attempt to build a
  locked tent. Building a vault on the host then unlocked the third
  stamp for the guest. The guest paid for the tent, confirmed a host
  save and reopened an independent copy. Both peers need wire revision 36.

### Regression, rendering and saved worlds

* The desktop suite recorded 345 passes including 42 extra
  executables and 2,238 checkpoints in 90 occupied slots. Crew,
  outings, construction, terrain, fishing and custom plans also passed
  with AddressSanitizer and UndefinedBehaviorSanitizer.
* With two identical views in a row the renderer stores the second
  frame's static intersections. It reuses them on the third while
  updating the light, sky, water, effects and moving models. On the
  Tekko, desktop and ARM emulation, color and depth matched full
  rendering through weather changes, mining, placing lamps and
  glass under a roof, rotation, zoom and detail changes. The terrain
  suite compared 8,110,080 rays and 544,000 light samples.
* The physical handheld matched the desktop on 44 outing captures
  and both test saves byte for byte. ARM emulation matched 42 images
  exactly. The two views of Pip differed at a single pixel. One
  floating-point value in each emulated save differed from desktop,
  a grazer position by less than 0.000008 blocks and a camera angle
  by less than 0.00000025 radians. All three systems opened each
  of the four files unchanged, played 240 more ticks, saved and
  reopened. For each input the continuation hashes agreed across
  systems. Both islands kept their terrain, buildings, stamps and packs.

### Native Tekko One measurements

The [display traces](measurements/display-3.9.csv) used the DRM
scan counter at 55.13 Hz, a four-island map, standard detail, range
36, two terrain threads, full sound mixing with muted output and a
save to temporary storage during each scene. Each row below covers
180 intervals after warmup. Paint includes the simulation and drawing
work before presentation. The second gallery run repeated the first.

| Scene | Median paint ms | p95 paint ms | One scan | Two scans |
|---|---:|---:|---:|---:|
| Fishing at the pier | 6.37 | 11.42 | 180 | 0 |
| Underwater lagoon | 10.34 | 11.68 | 180 | 0 |
| Wide 60-block plan | 14.58 | 17.59 | 179 | 1 |
| Walking with a follower | 11.37 | 13.92 | 180 | 0 |
| Search and gold marker | 10.87 | 12.57 | 180 | 0 |
| Sleeping grazers | 12.52 | 13.50 | 180 | 0 |
| Two unreachable followers | 11.75 | 13.96 | 180 | 0 |
| Sixteen tanks at noon | 13.91 | 19.09 | 178 | 2 |
| Sixteen tanks at night | 15.05 | 16.46 | 177 | 3 |
| Second night run | 14.93 | 16.74 | 177 | 3 |
| Second distant gallery run | 15.03 | 17.15 | 176 | 4 |

Across four runs, 5,383 of 5,400 gameplay intervals took one scan.
Of the 17 that took two, 16 occurred while panning past full tanks
and one in the wide preview. Menus target 20 fps and are separate in
the trace. The stationary fishing scene fell from 10.60 ms median
in 3.8 to 6.37 ms. The wide plan rose from 12.68 to 14.58 ms in these
samples. These short routes vary with timing and camera angle.

An isolated painting test on the same unit compared development
builds before and after the ray reuse and aquarium changes. It ran
without presentation or audio. Median work with a stationary camera
fell from 9.36 to 5.02 ms at the pier and from 14.21 to 8.50 ms at
the lit aquarium wall at night. With a moving camera the night wall
went from 14.29 to 13.76 ms and the flight from 8.90 to 8.94 ms. All
15 scene checksums matched. These figures measure the renderer alone.

In the [packaged scene survey](measurements/tekko-3.9.csv), all
21 images matched the desktop with one and two terrain threads,
the physical handheld and ARM emulation. Across 16 combinations of
scene and range, p95 presentation intervals ran from 18.26 to 19.06 ms.
Peak resident memory was 23,040 KiB. A separate 180-frame sample gave
18 ms median, 19 ms p95 and 23 ms peak at standard detail. At high
detail it gave 31 ms median, 36 ms p95 and 48 ms peak.

Three controller replays through the supervisor used SDL events with
the real gamepad connected. The outings run visited all eight pages,
tested locked rewards, held cast and reel, earned and pitched the tent,
set home and reopened it. Three of 1,508 gameplay intervals exceeded
1.5 frame times. None exceeded that threshold in the wide build preview
(104 intervals) or companion test (396). All three recorded music and
effects. Physical button feel and speaker quality still need a person
playing on the unit. No second console was attached.

### Installation

The update rehearsal rejected a damaged stage, unexpected prior files
and a running game. A simulated failure after moving the first binary
restored the previous files. The live update from 3.8 replaced the
game, playtest and checksum list. All seven managed files and their
seven rollback copies passed verification. The installed launcher
script started the game with KMSDRM, GLES2, ALSA, GA36-MB input and
55.13 Hz native sync. It returned from the title with status 0. All
15 profile checksums stayed unchanged. The temporary console test
directory was removed and storage synced.

## Moving cameras after 3.9

The [Tekko drawing comparison](measurements/paint-routes.csv) uses
the 3.9 source at `0447acd` and the candidate renderer with the same
`renderwalk.c` and `framesetup.h`. Runs 1 and 4 are the baseline.
Runs 2 and 3 use the new renderer. Each route warms up for eight
frames and measures 64 frames with two render threads. Run 3 also
checks each color and depth buffer hash against a separate pass with
one thread. The timed section covers `paint()` only. No display,
audio, player profile or file writes are needed on the handheld.

The hashes for all 17 routes agreed across the four runs. These
are the means of the two runs' medians and p95 values in ms.

| View | 3.9 median | Candidate median | 3.9 p95 | Candidate p95 |
|---|---:|---:|---:|---:|
| Camp turn | 8.43 | 7.95 | 12.26 | 9.42 |
| Down the stairs | 7.70 | 7.77 | 9.50 | 9.53 |
| Up the stairs | 9.07 | 8.50 | 12.98 | 9.53 |
| Night tanks | 13.66 | 11.39 | 14.01 | 11.74 |
| Nearest tanks | 10.08 | 10.29 | 10.32 | 10.59 |
| Distant tanks | 13.73 | 11.05 | 14.14 | 11.38 |
| Wide build preview | 11.05 | 9.26 | 15.39 | 12.57 |
| Standard preview | 13.03 | 11.21 | 16.60 | 13.96 |
| Pier at rest | 5.00 | 5.12 | 5.59 | 5.45 |
| Equal weight per route, all 17 | 10.12 | 9.28 | 12.01 | 10.49 |

Both preview routes rotate a 60-block plan eight times. The climbing
view, tanks and previews gained the most at p95. Close glass and the
descent cost slightly more. These measurements cannot predict missed
scans during play.

The terrain test passed on the physical unit, desktop and emulated
Cortex-A7. It checked 8,110,080 rays against a full walk, including
1,117,502 rays where the upward bound shortened the walk. The
draft tests checked clipped triangles against the scalar version
and 192 full views across 4,778 outline transitions at the split.
Desktop tests covered planning, building, fishing, outings and the
Rime Stag fight, including controller replays and saving. After
the offscreen checks the temporary test folder was removed from
the handheld. All 15 profile checksums matched the previous record.

## The Lantern Line 4.0

The [controller replay](measurements/lantern-line-4.0.mp4) starts from a
saved Haven character at the Glowdeep fork. Everything from opening
the route book to stepping off after a gold run goes through the SDL
event loop. The [six views](measurements/lantern-line-4.0.png) come
from that recording. It contains 33.8 seconds of 15 fps video and the
game's own music and effects. The first-person and chase cameras share
the same 30 Hz cart simulation. The clip shows the driver's controls,
a stop on the way out, the three letters, the camera change and an
18.93-second finish on seed 1701.

### Island and route checks

* On desktop and ARM emulation, `railtest` walked from camp to the
  depot, delivered in 727 and 547 simulation ticks, saved and reloaded
  mid-curve and earned the coat. The same 19 captures and 18 save,
  archive and lock files matched byte for byte. The tests cover
  construction, cost, recovery, steering, danger, the walk out and
  12,300 reversible positions. A cart touching a wall can pass. Its
  next move into the wall, ceiling, water or an occupied tile fails.
  A guest validates the whole cart against the final contents of
  every tile in a packet before applying any edits.
* The chase camera passed a full turn at the depot and 342
  silhouette comparisons under the station arches in both directions.
  Raising the beam left the entire rider visible. Each of the eight
  approaches to an outside bend has a chevron board that disappears
  when its support is mined.
* A generation sweep compared 16,384 fresh railways with the result
  of adding the line to untouched copies, including a four-island
  expansion in every eleventh case. The terrain matched on every
  pair. An earlier comparison with `f31742b` checked the original
  generation path on 1,024 seeds. New lines need a new island or an
  explicit copy. Changed tunnels and occupied sites remain protected.
* Save checks used a disposable local copy of the handheld profile.
  All nine primaries and both backups loaded. All nine ordinary copies
  reopened with the original terrain and no player relocation.
  Both eligible copies accepted an optional line. One wild grazer
  needed a dry landing clear of other bodies. Two test caves also
  verified that excavation cannot remove the floor beneath the player,
  a guest, a companion or Fern on either map size.
* Two processes with separate profiles exchanged real TCP commands,
  changes and checkpoint confirmations. The guest disconnected on a
  delivery. The host saved, reopened and occupied the parking spot.
  The guest rejoined nearby with the original letter, finished the
  route and kept an independent copy. A separate fragmented-input
  check exercises the 250 ms brake. A held throttle cannot restart
  the cart without another Go action. The network test used a local
  host and guest. A direct two-handheld cable was not tested.
* The headless `railsoak` paired two drivers across 96 islands for
  230,400 ticks. No cart passed through a rider or tunnel wall. The
  simulation exercised 8,901 reversals and 43,764 top-speed samples.
  All 2,016 sampled state messages decoded byte for byte. Add
  `--sweep` to run the full generation check described above.
* AddressSanitizer and UndefinedBehaviorSanitizer with leak detection
  passed the railway, controller ride, crew, field, terrain, camera
  comparison, play session and general polish tests. Earlier runs
  covered construction, outings and fishing as well.

### Presentation and play on the Tekko

The [display traces](measurements/display-4.0.csv) cover 12,336
intervals on the physical 55.13 Hz panel with standard detail, range
36, two terrain threads, the live score and a quiet mixer. The game
requests a background checkpoint during each scene. The temporary
profiles are on the handheld's RAM filesystem. They measure frame
pacing and simulation cost, not SD card write speed. The two railway
passes bracket the change to protect and relocate wildlife during an
optional island copy.

| Run | Gameplay intervals | One scan | Two scans |
|---|---:|---:|---:|
| Railway and viaduct, first pass | 3,108 | 3,107 | 1 |
| Glass and lamps | 1,440 | 1,439 | 1 |
| Fishing and underwater | 1,260 | 1,259 | 1 |
| Grazers and dens | 1,260 | 1,260 | 0 |
| Cloud Harbors | 1,440 | 1,439 | 1 |
| Railway and viaduct, final pass | 3,108 | 3,104 | 4 |
| All moving scenes | 11,616 | 11,608 | 8 |

No gameplay interval spanned three scans. The other 720 intervals
come from the timetable, Tide Log and care screens at 20 fps. The
median gameplay presentation interval was 18.140 ms and the 95th
percentile was 18.839 ms. The 95th percentile of CPU work before
presentation was 14.019 ms. The [release survey](measurements/tekko-4.0.csv)
checks eight scenes at ranges 24 and 36. Peak resident memory reached
27,128 KiB. The separate 180-frame detail test measured median
intervals of 18 ms at standard detail and 31 ms at high detail.

* The controller route on the console earned gold, stayed stopped
  with R2 held, whistled, stepped off and reopened the world. It
  recorded 1,471 gameplay intervals with none over 1.5 refreshes.
  The music and effect peaks were 14,500 and 9,726. Controller tests
  inject SDL events. They exercise the game, driver, display and
  mixer, leaving physical button feel and perceived volume for
  hands-on play.
* Both held and quick-tap duels landed three hits, took two hits,
  triggered the defeat screen, respawned with A and reopened with
  the expected vault contents and return marker. The Chorus Owl
  run finished in 13.17 seconds, registered 40 hits, averaged
  54.98 fps with two long intervals in 725 and reopened with the
  Echo Glove. The packaged playtest verified building, mining,
  crafting, equipment, backup selection, three copper breaks and
  drill audio in both camera modes.
* The [offscreen drawing run](measurements/rail-walk-4.0.csv)
  covers 22 routes of 64 frames. On desktop the full set matched
  color and depth with one and two threads. The new light field
  includes stationary lamps beyond the old emitter list. Desktop
  and ARM checks covered both map sizes, seams, dense lamps, edited
  regions, removal of the last lamp, 36,000 isolated light samples,
  544,000 emitter samples and 8,110,080 terrain rays.

### Regression and installation

The complete desktop test script reported 365 lines beginning
with `PASS`, including all 90 slots and 2,238 save cycles. A failed
write left the previous checkpoint intact and let the player retry.
The controller replay in a fresh process exercised retries, a win,
flight and a new island. The final comparison matched all 21 pictures
at both terrain thread counts and checked 16 scene and range pairs.
The packaged ARM program matched the desktop pictures under QEMU
and on the handheld.

Ten local update rehearsals included interruption, damage to the
staged package and an occupied game. On the GA36MB the update
replaced the game, the playable test and the manifest. The seven
managed files in 4.0 and in the retained 3.9 installation under
`pre-4.0` all verified. The installed launcher started 4.0 with
native 55.13 Hz sync, GA36-MB input and active ALSA playback.
The title exited with status zero and the launcher returned. All
15 profile files still matched their pre-update checksums.

The SHA-256 of the local `Lumenwild-4.0-Tekko.zip` was
`9d6d52b44063e0020ac4ee69f35fbd3195e09d147292e4853dedd7e0cc61d526`.

## Wind and Hearth 4.1

### Supper, visits and saves

The cooking replay on the Tekko earned the night market, walked to the
oven, cooked all four suppers on both timing settings across the run,
earned all 12 stars, tracked a visit, gave a meal with R1 and opened
the gift. It equipped Pastry Chef, switched to shoulder view and
reopened the island. All 860 gameplay intervals landed within 1.5
refreshes. The table recorded another 1,290 frames. The game mixer
registered a score peak of 21,040 and an effect peak of 7,367.

The desktop checks visit each neighbor, track the right request,
find the kitchen, reload a meal in progress and place the gift in
each rotation. Other cases cover missed taps, cancellation, blocked
ovens, switching recipes, feeding two players independently, duplicate
gifts and stale requests over the two-player link. Separate address
and undefined behavior checks passed for the cooking, village,
mill, interaction, workshop, crew and relic tests.

Nine copies of islands from save formats 4 through 7 opened, saved
and reopened without moving a player. Block data, inventories, player
records, vaults, creatures and clocks matched after the round trip.
Eight older files eligible for a pre-1.8 archive retained an exact
copy. Six islands had both village crews. None had the four courts.
Normal loading preserves the terrain and features of each island.

### Tekko One GA36-MB, A23 Panel 2

The [display trace](measurements/display-4.1.csv) records 180 intervals
per scene at standard detail with two terrain threads. On the 55.13 Hz
panel 1,978 of 1,980 intervals took one refresh. Rain and a close view
of a resident each took a second refresh once. Median and 95th
percentile intervals were 18.140 and 18.942 ms. The 95th percentile
time before presentation was 15.754 ms.

| Scene | Mean drawing and game time (ms) | Frames per second |
|---|---:|---:|
| Before village repairs | 10.88 | 55.13 |
| Mill running | 12.12 | 55.13 |
| Rain and a guest | 13.51 | 54.83 |
| Night market with two chefs | 15.51 | 55.13 |
| Ready oven | 10.08 | 55.13 |
| 187 ovens under glass | 14.17 | 55.13 |
| Ten home mills | 13.23 | 55.13 |
| Five stages and five bakeries | 13.55 | 55.13 |
| Close view of Kio | 13.70 | 54.83 |
| Cooking | 4.80 | 55.13 |
| Far Shores crossing | 11.60 | 55.13 |

The same 187-oven stress case previously averaged 22.65 ms and
40.76 fps. The [drawing check](measurements/paint-4.1.csv) covers
31 routes of 64 frames. Color and depth matched across both thread
counts for 1,984 views. Another 200 close-ups compared resident
pixels, depth and Field Lens silhouettes in both detail settings.
The [release survey](measurements/tekko-4.1.csv) peaked at 27,320 KiB
resident. In a separate 180-frame comparison, standard detail gave
median and 95th percentile intervals of 18 and 19 ms. High detail
gave 30 and 37 ms. Standard remains the default.

Both a held R2 and a sequence of quick taps dealt three points of
damage. Each route recorded three hit cues, two hurt cues, defeat,
a manual respawn, a return trip to the vault and a save. The first
hit reached presentation about 32 ms after queuing the input.
The Rime Stag fight took 12.50 seconds at 54.81 fps, with four
long intervals in 685. The checkpoint reopened with Rime Tread.
The packaged playtest also checked shoulder aim, wall fallback,
backup selection, building, crafting, drilling and mixer output.
These routes inject controller events into SDL. Button feel and
speaker volume still need a human listener.

### Regression and installation

The complete desktop script finished with 396 lines beginning with
`PASS`. Coverage includes all 90 slots, 2,238 durable checkpoints,
recovery after a failed write and live guest saves. All 21 captures
matched with one and two render threads. Both surveys covered the
same 16 scene and range combinations. An independent compile checked
all 49 main gameplay test programs with warnings treated as errors.

Eight installation rehearsals exercised a normal update, an active
game, a lock, an existing backup, stale files, a bad package, an
unexpected installation and rollback after the first replacement.
On the handheld, the update replaced the game, playable test and
manifest. All seven entries verified in 4.1 and in 4.0 under
`pre-4.1`. The installed game started through the supervisor with
KMSDRM, OpenGL ES 2, GA36-MB input, native sync at 55.13 Hz and
running ALSA output. The title exited with status zero, the launcher
returned and all 15 profile checksums matched. Temporary test files
were removed and storage synced.

The SHA-256 of the local `Lumenwild-4.1-Tekko.zip` was
`af61f83ce68477f4c9c16e8af0ad2431dbd1cac4626ef9e56c0432be813b513e`.

## New Trails 4.2

### Saved islands

The source of a New Trails copy is read twice. The second pass takes
both slot locks and checks the source, project sites and destination
again. Only the destination receives the new terrain. An ordinary copy
keeps its existing format. Adding areas uses format 18 and a 3,276-byte
state. The multiplayer wire revision is 39.

* The compatibility suite read formats 4 through 18, rejected truncated
  and inconsistent checkpoints and matched 18 reference islands from
  six versions of the generator. It checked all 31 combinations of the
  five projects, subsequent copies, existing progress, both map sizes,
  backups and pending saves. Tests distinguish an isolated plank placed
  by a player from a paved road.
* Nine disposable copies of older saves each went through three upgrade
  scenarios with AddressSanitizer and UndefinedBehaviorSanitizer. All
  27 kept the original files intact. Occupied sites stayed blocked.
* The court and parcel tests completed 24 trials and recovered 24 parcels
  on upgraded worlds. An earlier batch of 144 generated classic islands
  covered 576 of each.

### Following a route

The guide budgets up to 72 search steps per play frame and 512 in the
Atlas. Its 8,192 nodes include height. A roof, a bridge and the tunnel
underneath can be separate routes. A blocked route falls back to a
bearing. Edits trigger a check of the remaining path. The guide spends
no simulation ticks or world random numbers.

* Tests covered 544 routes and casting spots, 18 complete walks, all six
  Echo Hall note orders, 16 court completions, moving villagers, visiting
  players, doors, overhead clearance and water. A longer development
  run drove 3,250 trips across 250 seeds with the movement simulation.
* The [controller recording](measurements/new-trails-4.2.mp4) runs from
  World Select through a classic upgrade and a 72-block walk to Cedar
  Weir. All five L2 presses went through SDL. The player finished with
  13 of 16 planks and one seal. The test closed and reopened both saves.
  Six desktop runs passed on one or two terrain threads. In another run
  with both sanitizers, the same sequence completed despite slower frame
  delivery. The video samples the 320 × 240 framebuffer at 15 fps with
  game audio. SDL used a virtual controller and a 60 Hz software display.
* Both render configurations agreed on color and depth for 2,176 moving
  views, including road lights, a trial and route searches. Another 200
  close-ups checked the two resident detail levels and lens silhouettes.
  Audio tests checked the arrival chime, the mute setting and the mixer.

### Build and checks

The complete desktop script finished with 415 lines beginning with
`PASS`. The run covered all 90 slots, 2,238 durable checkpoints,
co-op commands, recovery, the three-hit combat replay, sleep and resume.
Both thread modes produced the same 21 captures across all 16 survey
combinations. A separate compile checked 52 gameplay test programs
with warnings treated as errors.

The local Tekko archive passed extraction and verification of all seven
manifest entries. The packaged ARM game completed the expedition,
lifecycle, grove, lagoon, Glowdeep and general tests under QEMU. Separate
ARM builds ran the classic, trail and sound suites. These are functional
checks. The last panel and ALSA output checks were on
[4.1](#wind-and-hearth-41).

The SHA-256 of `Lumenwild-4.2-Tekko.zip` was
`6b1765a80ddc3202ba8120137fdff539f411aacc4430cd05bee09e64282ea83e`.

## Lightworks 4.3

[The 2 minute 16 second controller run](measurements/lightworks-4.3.mp4)
follows a new Haven save. The game draws the route, arrows, materials
and rewards during play. The recording takes 15 samples per second
from the 320 × 240 desktop image and uses the game mix. It shows an
SDL virtual pad run. The physical Tekko last ran
[Wind and Hearth 4.1](#wind-and-hearth-41).

### Rooms and building

* Three pad runs started on islands 1701, 1705 and 1750. They turned
  17, 24 and 15 prisms, collected all three rewards, tried the matching
  plans, put on Lamplighter and reopened the checkpoint. The first run
  reached Amber Turn in 27.17 seconds, Twin Tide in 54.53 and Star Loom
  in 88.13. Its output peak was 19,233 in signed 16-bit audio.
* The extended hall test covered 768 room layouts across both map
  sizes, both orientations and all four modes. Its 64 trips from camp
  to the vaults and back used 1,391 L2 actions. No trips needed a
  reset or terrain change. Island 1750 exercises a path where the
  guide had switched back to a surface route partway down the stairs.
* Tests covered fixed walls, linked turns, exact door and cache
  sightlines, full inventories, duplicate claims, half-completed rooms,
  held-open doors, shared rewards, the coat, guides, and changing the
  order of the rooms. A blocked copy leaves the source untouched.
  Tested conflicts include excavations, beds, crew, pets and fishing.
* Sun Arch uses 24 planks, four glass, two lanterns and one sunstone.
  All eight personal plan orientations passed. Fixtures cover glass and
  water, two sources, unpowered loops, range and map edges, exact
  refunds, history after automatic door changes and all 192 parts.
  The 123-sample mixer test peaked at 24,728.

### Persistence and co-op

Format 19 appends four bytes to the old 3,276-byte body. Unmodified
older worlds keep the format required by their own contents.
The tests verified the old file byte for byte after an in-place
upgrade, recovery and a worker save. All peers use wire revision 40.

Two game processes with separate directories connected over local TCP.
One player lit each side of Twin Tide. The guest saved a copy and left.
After the host reopened, the guest rejoined and collected the reward.
A repeat request left both packs unchanged. Both players' copies
reopened with the correct materials, score and outfit. This checks
host authority on a local computer. The test used no USB cable.

### Release checks

The full desktop test run produced 431 lines starting with
`PASS`, including 90 occupied slots and 2,238 durable checkpoints.
Both worker configurations produced the same 21 verifier captures.
The survey covered all 16 scene and range combinations. A separate
compile treated warnings as errors for 55 gameplay tests. Address
and undefined behavior sanitizers passed 49 checks in six executables
covering light parts, vaults, classic copies, trail navigation,
builder history and live crew saves.

The ARM archive passed extraction and the seven checksums.
The packaged game completed the expedition, lifecycle, grove, lagoon,
Glowdeep and general routes under QEMU. ARM builds of the vault, light,
render and crew tests also passed. On each architecture the two render
modes agreed on 2,560 moving views and 200 close-up resident views.
Panel pacing, speaker sound and real stick feel await another device
session.

The SHA-256 of `Lumenwild-4.3-Tekko.zip` was
`35c855313bed6afbcc5020891012331401fe82ead63d3efa5d89d418c3af0c12`.

## Steady Hands 4.4

The [controller run](measurements/steady-hands-4.4.mp4) and
[320 × 240 captures](measurements/steady-hands-4.4.png) use the desktop
game. The most recent physical measurements are still in
[Wind and Hearth](#wind-and-hearth-41). No panel timing or real stick
calibration was measured for this build.

### Movement and controls

* The contact test exercised 10,250 presentations with local and guest
  input, turns at four refresh rates, both stair approaches and a clock
  wrap. The camera must keep the simulation's target and placement face.
  A separate contact sweep covered 13,239 wall and floor projections
  within half a pixel on each axis.
* On a 15-second, 55.13 Hz simulated pan at 0.075 radians per tick,
  three blocks from a square wall, the aim changed faces 107 times.
  An instrumented comparison with 4.3 counted 53 backwards steps and
  17 stationary steps locally, then zero of either with the new camera.
  The same guest trace went from 54 backwards and 90 stationary to
  zero of either. A step of 1 is the distance of a perfectly even turn.

| Trace | RMS deviation from 1 in 4.3 | RMS deviation from 1 in 4.4 | Steps over 1.7 in 4.3 | Steps over 1.7 in 4.4 |
| --- | ---: | ---: | ---: | ---: |
| Local | 0.608 | 0.313 | 76 | 36 |
| Guest | 0.909 | 0.307 | 146 | 36 |

Short forward corrections can still occur at a contact change. These
checks model the interval between display updates. They do not measure
the time it takes the console to produce a frame.

* 132,098 default stick readings matched the original calculation exactly.
  Both curves and travel limits, drift at center, unplugging, interrupted
  samples, old preferences, damaged extensions and retry after a failed
  settings write passed. The controller script edited both sticks,
  canceled, saved, reset and reopened the profile.
* A scripted SDL controller opened the Pack and the belt editor, wrote
  a name, canceled a replacement and equipped with R2 held. It moved up
  to the arch, stopped at X 63.28 and placed one plank with L2, leaving
  15 of the 16 planks. A second island saw the same layout and its own
  counts. The shelf exercised all 27 choices, six slots, stale writes,
  damaged or newer records, lock conflicts and interrupted saves.

### Rendering

Two render threads and a single thread agreed on both color and depth
over 2,560 moving views. All 40 desktop scene checksums matched 4.3.
Another 144 views exercised crossed beams, steep pitches and the center
seam. The stress route also checked 768 vault layouts and 64 round trips
from camp with 1,391 L2 actions.

For a development comparison the desktop renderer replayed 64 camera
poses after eight warm-up frames. It timed 18 consecutive calls of the
lighting pass per pose, with six runs of each version in alternating
order. The median of the six run medians in the 192-lamp scene fell
from 0.720 to 0.442 ms. The corresponding single-arch results were
0.0025 and 0.0021 ms. Both implementations produced the same color
checksums for each comparison. The desktop was also compiling tests.
These numbers isolate the lighting code and give no handheld FPS estimate.

### Release checks

* The desktop suite completed with 441 PASS lines including the
  21 matching captures. All 57 game test sources passed the separate
  warning-as-error syntax check.
* The complete AddressSanitizer and UndefinedBehaviorSanitizer rerun of
  eight programs passed with 64 PASS lines. The first attempt overlapped
  an emulated test on the same local TCP port and stopped at host startup.
  The successful run included the co-op tests and the SDL belt session.
* ARM builds of the camera, stick, lighting, scene, co-op and belt tests
  passed under QEMU. A guest equipped a saved layout with the 44-byte
  command, kept a copy and rejoined. The island format remains 19.
  The link uses revision 41 on both ends.
* Two independently staged packages with different permissions and
  timezones matched byte for byte. The extracted ARM game passed its file
  integrity check and Expedition, lifecycle, grove, lagoon, Glowdeep and
  general runs under QEMU.

The SHA-256 of `Lumenwild-4.4-Tekko.zip` was
`332fcd3e39af92184e4597052440438ff836191db17cf46e4d40e5a156f50cdb`.

## Sunbrace 4.5

### Combat and practice

* 1,225 live wisp contacts swept 35 lead times and 35 facing angles.
  The tests covered a single return per press, damage, recoil, healing,
  the final recovery tick, two attackers, a swing from behind, lamp
  safety, a resident crossing the line and a pane of glass. A miss
  still let Tide Ward protect its wearer. The checks included the
  return chime, pickup counts and a single credit for a defeat.
* The controller trial ran at all ten look speeds with two reaction
  delays. Cases included manual override, loss, retry, four charm times,
  rank by accuracy then time, a locked file and a damaged record.
  The [desktop clip](measurements/sunbrace-4.5.mp4) records 6 gold catches
  in 507 simulation ticks with no misses. None of 1,013 sampled intervals
  exceeded 1.5 frame periods at 60 Hz. The video samples 15 frames per
  second and uses the game's mixer.
* Twenty-five new expeditions on seeds 1701–1724 and 1750 took the
  berry trade, west mine and glass recipe to a fitted mirror before
  night. Each run saved and reopened on the east road, caught six blows,
  collected 12 sunstones and returned to the profile with Daybreak
  equipped. End health ranged from 7 to 10.
* The trigger test swept 32,768 possible rest values during a page
  change. A held R2 left movement and L2 available. It had to return
  below the release threshold before another strike. The test placed
  one plank from the saved belt and counted the remaining inventory.

### Saves, co-op and older content

The layout is 3,328 bytes for the simulation state and 160 for a
command. A fitted Sunbrace adds 48 bytes to a format 19 island.
The upgrade test compared the pre-4.5 archive byte for byte, completed
a worker checkpoint, reopened a two-owner island and rejected 12 bad
updates. The TCP test combined an entire guest tap into one host tick
and checked one hit, one reward, both saves and rejoining. Use wire
revision 42 throughout a crew. This ran over local sockets.

The extended vault check covered 768 layouts and 64 round trips
with 1,391 interactions. Color and depth hashes on desktop matched
the 4.4 baseline for all 40 camera routes. Seven programs ran under
AddressSanitizer and UndefinedBehaviorSanitizer with leak checking.
All 59 syntax checks passed with warnings treated as errors. Six ARM
test binaries and six modes of the packaged game ran under QEMU.

### Sunbrace on Tekko

The GA36-MB Panel 2 ran the same six catches in 16.9 s. No interval
out of 931 crossed 1.5 refresh periods at native 55.13 Hz. The game
opened KMSDRM, OpenGL ES 2, the GA36-MB controller and ALSA. All
six impact cues fired, the trial saved a record, and retry worked.
Separate SDL runs used a saved belt, held a trigger across a page
change, captured a 60-block build, mirrored it, placed it once,
undid and redid it, walked through the entrance and reopened the save.
No wide preview interval out of 104 exceeded 1.5 periods. These
events are injected into the game process. They do not measure
physical button travel or perceived speaker balance.

* The [village trace](measurements/display-4.5.csv) covers 180 intervals
  in each of eleven scenes including the running mill, rain and 187
  ovens. 1,977 intervals used one refresh. The night market used two
  twice and the close conversation once. Median and 95th percentile
  intervals were 18.139 and 18.979 ms. The 95th percentile game and
  draw time was 15.727 ms.
* The [moving camera test](measurements/paint-4.5.csv) matched both
  thread counts for 2,560 views plus 200 close views of residents
  including Field Lens silhouettes. At the 192-projector limit the
  95th percentile drawing time reached 19.501 ms, over the 18.14 ms
  panel budget. The other 39 scenes were below that budget at p95.
* The [packaged game survey](measurements/tekko-4.5.csv) covered
  sixteen combinations of scene and range. Resident memory peaked at
  27,656 KiB. In a separate 180-frame comparison, standard detail
  measured 18 ms median and 19 ms at p95. High detail measured 31
  and 36 ms. The handheld matched all 21 desktop screenshots. The
  packaged playtest also checked a mine and rebuild, vault transfers,
  shoulder aim against a wall, the backup selection and a failed load.

### Build and delivery

The complete script reported 450 lines beginning with `PASS`.
Two independent builds in different time zones and with different file
creation masks produced identical archives. The SHA-256 of
`Lumenwild-4.5-Tekko.zip` is
`5643251502cc2eb535cdcbb47bd0e21cf8499b31d6041b28dcc54d640f068c69`.
Fifteen local update rehearsals covered a missing supervisor, an
occupied game, a read-only mount, an existing backup, bad inputs and
interruptions after each replacement. A separate pre-update copy
verified all 483 installed files and 15 profile files.

The connected handheld retained 4.1 in `pre-4.5`. Only the game,
playtest and manifest changed. All seven checksums passed for both
installs. The installed title opened under the supervisor with a
scratch profile and active ALSA output. It exited cleanly and the
launcher returned. The final comparison covered all 491 game files
including rollback copies. All 15 live profile files retained their
checksums.

## Music Room 4.6

The release archive `Lumenwild-4.6-Tekko.zip` has SHA-256
`7092337bcba18739818a624c1fbb79720795205f0cc3521d43627cfeff7f5b75`.
Two packaging runs produced the same bytes. The package itself passed
24 checks under ARM emulation. [Watch and hear the game](measurements/music-room-4.6.mp4)
or [see the control sequence](GUIDE.md#music-room--46).

The desktop suite reported 460 passes including all 21 identical captures.
All 61 syntax checks treated warnings as errors. Song, controller, crew,
light, Sunbrace, belt, polish and interaction tests ran under AddressSanitizer
and UndefinedBehaviorSanitizer with leak checks. Six additional ARM programs
ran under QEMU. The extended explorer walked from camp to vault and back
on 64 islands using 1,391 interactions without a reset or a terrain edit.
Across 25 seeds the first-night test gathered materials, made a Sunbrace,
caught six wisps and reopened the world with Daybreak equipped.

* Music tests ran all 60 key, feel and tempo combinations, checked 13,017,588
  muted samples and exercised 32 voices. The dense 128-note pattern peaked at
  20,506 in the mixer test. Both pattern pages survived 32 undos and redos.
  All eight local records were exercised, including damaged and newer files.
* Edits to different pitches in one byte merged. Overlapping changes exercised
  both conflict choices, another late edit and retry. Local TCP tests checked
  a simultaneous duet, disk confirmation, independent guest copy and rejoin.
  Both players need revision 43. State is 3,616 bytes and Cmd is 160 bytes.
  A score on disk uses version 21. The prior save is retained on upgrade.
* A scalar reference agreed with 12,980,562 beam samples at five zooms.
  Serial and two-worker renderers agreed on color and depth for 2,560 views,
  including a crowded village and the 192-projector test scene.

### Music Room on Tekko

On GA36-MB Panel 2 the game opened KMSDRM, OpenGL ES 2, the controller
and ALSA at native 55.13 Hz. All 21 handheld captures matched desktop.
The [route](measurements/tekko-4.6.csv) covered 16 scenes and peaked
at 27,744 KiB RSS. The [moving camera run](measurements/paint-4.6.csv)
matched all 40 pairs of 4.5 color and depth hashes on this device.
With 192 projectors, median paint fell from 17.393 to 14.161 ms.
The 95th percentile fell from 19.501 to 16.345 ms, with a 21.280 ms peak.

The [DRM trace](measurements/display-4.6.csv) from `src/roompace.c`
tracks display scans separately from rendering. All 720 intervals across
the playing box, editor and record case used one scan each. Their 95th
percentile work times were 12.373, 1.186 and 1.238 ms respectively.
In the 192-projector stress scene 234 intervals took one scan and six
took two. A single scan takes about 18.14 ms.

A 50-stage SDL run placed a box, edited two parts, undid and redid a
note, named a record, held R2 through save, played it and reopened the
island. Its PCM peak was 23,019. The staged package also passed building,
mining, matching, map, journal, pack, workbench and save recovery on
the handheld. These runs injected controller events and used isolated
profiles. Physical button feel and sound from the speakers still need
a player. All 15 update rehearsals passed, including interruption after
each file replacement.

The update preserved 4.5 in `pre-4.6`. The new title started from the
installed folder under the launcher supervisor with a temporary profile.
It produced 64,992 nonzero audio samples, exited with status zero and
returned to the launcher. All 499 game files matched the expected hashes,
including the rollback copies, and all 15 live profile hashes were unchanged.

## Lantern Lodge 4.7

Two clean builds of `Lumenwild-4.7-Tekko.zip` matched at SHA-256
`f84bb623195c882477339544289c2fe2f46c3a5068f7e4b5ea6db6f745d1b1d7`.
The ZIP passed all 24 package checks on emulated ARM. [See the guests](measurements/lantern-lodge-4.7.png)
or [watch the controller route with game audio](measurements/lantern-lodge-4.7.mp4).
The clip starts with an earned Lodge plan and supplies in a test profile.
The separate fresh-world run below earns the plan and every ingredient.

* The desktop suite reported 468 passes, including 21 identical captures.
  All 63 programs in the test loop passed syntax checks with warnings as
  errors. Ten ran under AddressSanitizer and UndefinedBehaviorSanitizer
  with leak detection. Eight passed as Cortex-A7 binaries under QEMU.
  We repeated 25 first nights and 64 trips to the prism vaults.
* A new Haven island reached trust three in the east village. After
  mining copper and stone, cutting a cedar and crafting a vault and
  cot, the player built the Lodge, set their return point, invited Cress
  and reopened the save. An obstructed Nursery attempt preserved the
  hill and all supplies. Moving east one tile let the player irrigate
  four crops, serve supper and save the Herb Range plan. This took
  3,514 simulation ticks including the original Homestead journey.
  This additional test passed on desktop, with both sanitizers and
  under ARM emulation. Run it from the repository root with

```sh
(
  cd src
  d=$(mktemp -d)
  cc -std=c11 -O2 -Wall -Wextra -Werror $(pkg-config --cflags sdl2) \
    firstlodge.c $(pkg-config --libs sdl2) -lm -o "$d/firstlodge"
  "$d/firstlodge" "$d/profile"
)
```

* Tests cover all four guest stories, 24 repeat trades and all four
  rewards in use. They check exact costs, all rotations, invalid
  claims, edits to a furnished room, guest collisions, 17 damaged
  saves and a 128 to 256 copy. Two loopback game processes submitted
  the same gift. Only one pack paid, one receipt arrived and both
  players could reopen independent copies and rejoin. That exercise
  uses wire revision 44. A two-console USB bridge remains untested.
* The new spark renderer combines two projections of each glow.
  Against the scalar reference, 12,980,562 beam and 184,320 spark
  samples matched across five zooms with depth intact. One and two
  threads agreed on all 2,688 views in 42 scenes on desktop, ARM
  emulation and the handheld. All 40 returning Tekko scenes kept
  their previous color and depth digests.

### Lantern Lodge on Tekko

GA36-MB A23 Panel 2, KMSDRM, GLES2, ALSA, native sync. The 16
[packaged routes](measurements/tekko-4.7.csv) had median intervals of
18.128–18.155 ms, p95 at most 19.009 ms and peak resident memory
27,808 KiB. The 180-frame standard-detail pass measured 18 ms median
and 19 ms p95. High detail took 31 and 36 ms. The handheld also matched
all 21 desktop test captures byte for byte.

| Scene | Frames presented on the next scan | Median paint | p95 paint |
| --- | ---: | ---: | ---: |
| Music Box and autosave | 240 / 240 | 10.316 ms | 12.947 ms |
| Music editor | 240 / 240 | 1.076 ms | 1.189 ms |
| Record Case | 240 / 240 | 1.120 ms | 1.238 ms |
| 192 projectors | 238 / 240 | 14.064 ms | 17.497 ms |
| Four guests | 240 / 240 | 9.959 ms | 11.163 ms |
| Four guests and Innkeeper in shoulder view | 240 / 240 | 9.963 ms | 11.680 ms |

The [display counter](measurements/display-4.7.csv) recorded two
double-scan intervals, both at the projector limit. The separate
[offscreen pass](measurements/paint-4.7.csv) took 13.387 ms median
and 15.474 ms p95 in that scene, compared with 14.161 and 16.345 ms
in 4.6. These are measurements from one console.

The handheld has no SDL virtual joystick driver. After the desktop
test driver failed to initialize, the same 68-stage route built with
`LW_EVENT_PAD` used the opened GA36-MB controller and isolated input
events. It built, furnished, invited, opened the vault, checked the
register, planted, delivered, saved and reopened. PCM peaked at 21,330.
The 50-stage Music Room route and the packaged play test passed too.
These isolated profiles exercise controller events and the game mixer.
Physical button feel and speaker sound still need a player. All 15
installer rehearsals passed, including interruption at each replacement.

## Bell Run 4.8

[Watch Sky Crown with game audio](measurements/bell-run-4.8.mp4) ·
[See the two jumps, route and outfit](measurements/bell-run-4.8.png) ·
[Build a first course](GUIDE.md#bell-run--48)

Two independent builds of `Lumenwild-4.8-Tekko.zip` produced SHA-256
`f909caf9d7e55d51afb970fad3af4994563b64aa39efc8cec00afddefe83351e`.
The desktop suite printed 486 lines beginning with `PASS`. The 66 syntax
checks treated warnings as errors. Fifteen programs ran under AddressSanitizer
and UndefinedBehaviorSanitizer with 104 passing checks. Twelve ARM test
programs and 24 checks on the packaged binaries passed under QEMU.

### The island, the course and the crew

* A fresh Haven on seed 1701 supplied the first Bell Yard. The player
  dug stone, filled the holes, crafted cut stone, built the course, rang
  all three bells, saved and reopened. The lap took 61 simulation ticks.
  The complete route took 1,495 ticks.
* The independent Sky Crown run used supplied stock on a natural site.
  Its 62 controller stages covered the 3D preview, clock, course map,
  instructions, spring jumps, five bells, record, order, Skyrunner
  outfit and reopen. The accompanying video uses gameplay sound from
  the game mixer.
* 976 starts included jumping and moving on the same tick, all 81
  sample positions on each spring and a custom lip. Another 2,304
  launches covered walls, ceilings, hard falls, fleece, rebounds and
  holding B. A player with or without boots could back away from
  1,296 precarious positions at edges and corners.
* A 13th course exercised the 12-record limit. A tie preserved the
  earlier bell order. A 128-to-256 copy retained a running lap and its
  prior record, then finished independently. The tests rejected 34
  malformed maps and records. Moving an aimed block or changing the
  held item invalidated a queued use.
* A two-seat game over local TCP exercised simultaneous runners,
  a guest finish, a single island bonus, independent saves and rejoin.
  A release in the same packet group preserved the original B and L2
  action. The state is 4,004 bytes, a command at most 160 bytes and
  the wire revision is 45. This does not test a two-console cable.
* The extended runs covered 768 vault layouts and 64 camp-to-vault
  round trips with 1,391 actions. The lighting test compared 12,980,562
  beam samples and 184,320 sparks with the scalar path.

### Bell Run on Tekko

The connected GA36-MB ran KMSDRM, OpenGL ES 2, ALSA and the GA36-MB
Gamepad at native sync. The median scan period from the
[display trace](measurements/display-4.8.csv) was 18.139 ms.
1,916 of 1,920 intervals covered one scan. The remaining four
covered two. Medians and p95 below measure game and drawing work.

| Scene | Next scan | Median | p95 |
| --- | ---: | ---: | ---: |
| Music Box | 239 / 240 | 10.378 ms | 13.371 ms |
| Music editor | 240 / 240 | 1.064 ms | 1.179 ms |
| Record Case | 240 / 240 | 1.112 ms | 1.223 ms |
| 192 projectors | 238 / 240 | 13.994 ms | 17.198 ms |
| Four guests | 240 / 240 | 9.988 ms | 11.549 ms |
| Innkeeper in shoulder view | 239 / 240 | 10.038 ms | 11.758 ms |
| Bell Run | 240 / 240 | 8.738 ms | 10.329 ms |
| Skyrunner in shoulder view | 240 / 240 | 9.409 ms | 11.172 ms |

In the [moving camera tests](measurements/paint-4.8.csv), one and two
threads matched for all 2,816 views and for 200 nearby residents.
All 42 older routes retained their 4.7 color and depth hashes when
compared on the same platform. The [packaged survey](measurements/tekko-4.8.csv)
peaked at 27,780 KiB of resident memory. Over a separate 180 presents
per mode, standard detail took 18 ms median and 19 ms p95 including
sync. High detail measured 31 and 36 ms. All 21 packaged reference
screens matched desktop byte for byte.

On the console Sky Crown finished in 409 ticks (13.63 s) with a PCM
peak of 18,571. The 68-stage Lodge and 50-stage Music Room tests
passed. The packaged playtest also checked placing and mining, camera
fallback against a wall, vault transfers, recovery, a rejected save
and an independent copy. Scripted controller events and recorded
mixer output cannot judge physical button feel or speaker balance.

Fifteen local installer rehearsals covered a busy game, missing
supervisor, read-only storage, damaged files, a backup collision
and interruption at every replacement. The pre-update archive matched
all 507 installed files. The scratch runs left all 15 profile files
unchanged.

## Build Lists 4.9

[Watch the first Bell Yard build](measurements/build-lists-4.9.mp4) ·
[See the Tekko captures](measurements/build-lists-4.9.png) ·
[Find the controls](GUIDE.md#build-lists--49)

Two builds of `Lumenwild-4.9-Tekko.zip` with different time zones and
file creation masks produced SHA-256
`97c82b67a8540ea01a4b0a22ae40b7c545c7753f07d6d0101f0a2c01c0b831de`.
The desktop suite printed 501 lines beginning with `PASS`. All 68
test programs passed strict syntax checks. Eighteen programs completed
122 checks under AddressSanitizer and UndefinedBehaviorSanitizer. QEMU
ran 15 Cortex-A7 test programs and 24 checks from the packaged build.

### From a list to a finished build

* The 51-stage SDL run started with Haven seed 1701 and ordinary starter
  stock. It chose Bell Yard in the index, pinned the missing stone,
  mined and backfilled three holes, cancelled the review, confirmed
  the next one and built the course. The checkpoint retained the filled
  ground, one plank, one cut stone, two lanterns and a three-bell time.
* The comparison with individual crafting covered 25,776 lists including
  2,907 oven cases and 11,410 withdrawals. Every item delta, leftover
  and score matched. The 358 equipment checks covered all 58 plans and
  their valid material choices across Haven and Creative.
* A 60-cell drawing ordered nine times took 1,080 fleece from two stores.
  Another drawing with twelve parts retained its mirror, turn and pin
  across a rename. A replacement invalidated the old geometry. Foreign,
  truncated and damaged pins were ignored. A newer list file survived
  an attempt to write a pin. None of these conditions blocked the world
  checkpoint.
* In two processes over loopback TCP, the host removed a stone in the
  tick of a guest's confirmation. The order left both inventories intact
  until the guest reviewed the replenished stock. After rejoining, the
  guest copied three ladder blocks from the world, prepared two copies
  with two planks and retrieved all six ladders on the third connection.
  The private drawing never entered the host's library. This exercises
  the game protocol. Direct USB play between two handhelds remains
  unverified.
* On **private copies**, the 4.8 and 4.9 Cortex-A7 readers loaded nine
  primary islands and two fallback files in formats 4 through 7. Both
  versions rewrote all eleven byte for byte identically to each other
  and reopened the same world and player state without moving a player.
  List pins need no change to the world format. Peers use wire revision 46.
* Every index row, all 32 guide articles and 52 font glyphs at three
  sizes passed checks including clipping, cursor return and centred totals.

### Build Lists on Tekko

The GA36-MB ran SDL KMSDRM, OpenGL ES 2 and ALSA. Controller events
were scripted. The list route finished the lap in 88 ticks (2.93 s).
The desktop film records another run at 15 fps with the original audio.
Nine menu and list captures matched the film frames exactly. The other
eight captures came from moving scenes. The contact sheet uses the
handheld's captures. Sky Crown (411 ticks), all four Lodge guests and
Music Room with a held trigger through save and exit also passed on
hardware. The packaged binary matched **21 of 21** desktop verification
images.

[Display timing](measurements/display-4.9.csv) used ten scenes of 240
presents at native sync with mixing enabled. A typical scan occupied
18.139 ms (55.13 Hz). **2,395 of 2,400** frames reached the next scan.
Music Box, 192 projectors, Innkeeper, Skyrunner and gathering each took
one extra scan once. These short runs do not guarantee every future frame.

| Scene | Median paint (ms) | 95th percentile (ms) | Next scan |
| --- | ---: | ---: | ---: |
| Gathering for a 60-block drawing | 9.250 | 10.780 | 239/240 |
| Scrolling a 276-batch review | 1.309 | 1.487 | 240/240 |
| 192 projectors | 13.356 | 16.198 | 239/240 |
| Bell Run | 8.571 | 10.372 | 240/240 |
| Skyrunner | 9.321 | 10.884 | 239/240 |

[Moving camera test](measurements/paint-4.9.csv) matched color and
depth with one and two render threads in 2,944 views on each platform.
All 44 earlier scenes kept the same depth hashes as 4.8 on their
respective platforms. Only the two race scenes changed color. The
blocked build preview now clears during a race. The [packaged route](measurements/tekko-4.9.csv) reported 27,792 KiB peak RSS and a worst
95th-percentile paint time of 15.089 ms in the village at range 36.

* [Lighting comparison](measurements/lighting-4.9.csv) replayed the
  same 192-projector layers in alternating order. Computing the falloff
  once per column reduced median two-thread lighting time from 6.073
  to 5.360 ms. The 95th percentile fell from 7.109 to 6.178 ms. Six
  pixels out of 30,720,000 differed by one channel level across the
  warm-up and measured draws. The new scalar and vector paths matched
  exactly over 451,428 samples and 144 full beam renders.
* [Text comparison](measurements/text-4.9.csv) used ten draws per
  batch, alternating implementations. All 480 pairs matched pixel for
  pixel. Indexing the ink in the font reduced median guide drawing from
  0.654 to 0.386 ms, workbench from 0.801 to 0.524 ms and the isolated
  HUD from 0.568 to 0.454 ms.

Fifteen local installation rehearsals covered a busy console, damaged
staging, an intervening launch and restoration after each of three file
replacements. On the idle Tekko the updater changed the game, play test
and checksum manifest. It verified all seven entries in both the live
folder and the 4.8 rollback in `pre-4.9`. The installed title opened
and returned to the launcher. All 15 existing profile files kept
their original hashes.

## Turtle Cove 5.0

[See the handheld captures](measurements/turtle-cove-5.0.png) ·
[Watch a rescue with sound](measurements/turtle-cove-5.0.mp4) ·
[Find the controls](GUIDE.md#turtle-cove--50)

Two builds with different time zones and file creation masks produced
`Lumenwild-5.0-Tekko.zip` with SHA-256
`8b02de8837f1a2fe483af12e5faf6616d7f3fafe9b1bc02e680fa462f09a422f`.
The full desktop run printed 516 lines beginning with `PASS`. All
70 programs passed the syntax checks. Twenty-two ran under
AddressSanitizer and UndefinedBehaviorSanitizer, with 147 passing
checks. QEMU ran 17 Cortex-A7 programs and 24 checks from the package.

### Water, building and persistence

* The six island layouts supplied 144 hatchlings with reversible
  paths to their nests, 5 to 26 blocks long. In 75 simulations each
  stroke was checked for collisions every tick. The longest trip took
  196 ticks. Blocking the route with a wall, then reopening one
  submerged cell, tested waiting and recovery.
* A four-player stress test found a bug on seed 362973. A roof above
  an unclaimed site could move its hatchling onto a swimmer. The first
  change to the water or headroom now fixes the family's positions.
  A targeted test repeats that build beside a swimmer, modifies the
  pool and reloads it. The wider rerun covered 1,024 islands and
  14,848,000 simulation ticks.
* Both map sizes exercised the first transition from format 23 to
  24, an existing archive in the way, a retry and three saves. A
  mid-stroke save also survived expansion from 128 to 256. Refused
  updates included two owners for one hatchling, a blocked nest and
  changes to either end of a stroke.
* A host and guest on TCP called two hatchlings in the same tick,
  saved independent copies, reconnected during the rescue and
  brought both home for a single reward each. The test used the
  game protocol on one computer. Direct USB between two consoles
  remains unverified. All peers need wire revision 47.
* On private copies of 11 island and fallback files, the 4.9 and 5.0
  ARM readers restored the same players and terrain. No arrival
  moved. Their checkpoints were byte-identical to each other after
  the asynchronous save and reopen test.

### Turtle Cove on Tekko

The GA36-MB ran SDL KMSDRM, OpenGL ES 2 and ALSA with the gamepad
open. Scripted SDL events started at camp on Haven seed 1701, opened
the chart, brought three hatchlings home and equipped Shellback.
The run used Wave Dash, saved and reopened with all three home and
ten health. The contact sheet uses six of 19 verified handheld
captures. The 68-second film records the same route on desktop at
15 fps with the game's audio.

* During that controller route, 2,234 of 2,236 gameplay intervals
  were within 1.5 scans. Gameplay averaged 18.153 ms. All 51 live
  log intervals were within budget. The 27 static menu intervals
  averaged 48.993 ms. The 16 transitions included loading and
  saving, with a peak of 113.986 ms.
* [Display timing](measurements/display-5.0.csv) recorded 17 scenes
  of 240 frames at native sync. **4,078 of 4,080** took one scan.
  Projectors and Innkeeper each took one extra scan once. All
  1,680 cove presents took one scan, averaging 18.139 ms.
  Their combined 95th-percentile paint time was 11.754 ms.
* [Moving camera checks](measurements/paint-5.0.csv) matched color
  and depth for 3,392 views using one and two threads. Another
  200 close-ups included Field Lens silhouettes in both detail modes.
  The highest 95th-percentile paint time was 15.511 ms in Pair.
* [Packaged route](measurements/tekko-5.0.csv) measured 27,584 KiB
  peak RSS. At range 36 the storm in shoulder view had the longest
  95th-percentile paint time at 14.748 ms. Standard detail gave an
  18 ms median in the 180-present comparison. High detail gave 31 ms.
  The package matched all 21 desktop verification images.
* Build Lists finished its course in 88 ticks. Sky Crown finished in
  409 ticks. The Lodge and Music Room controller routes, the latter
  holding R2 through save and exit, also passed on the console.

The updater passed 15 rehearsals including an intervening launch,
a damaged package and restoration after each swap. On the idle
Tekko, it checked seven live entries and seven retained 4.9 entries
in `pre-5.0`. The installed title opened and returned to the
launcher. All 15 original profile files kept their hashes.

## Waymarks 5.1

[See six Tekko screens](measurements/waymarks-5.1.png) ·
[Watch the walk home with sound](measurements/waymarks-5.1.mp4) ·
[Find the controls](GUIDE.md#waymarks--51)

Two package builds produced `Lumenwild-5.1-Tekko.zip` with SHA-256
`0ae83a6e3a1bb67904b8aa5592b4b76010e0e7dad4638306bb181d0cbc51ad9c`.
The desktop suite printed 526 lines beginning with `PASS`. All
73 programs passed syntax checks with warnings treated as errors.
AddressSanitizer and UndefinedBehaviorSanitizer covered 25 programs
with 157 passing checks. Twenty Cortex-A7 programs ran under QEMU
with 116 passing checks. The packaged game passed 24 more.

### The way home

* Tests filled 12 adjacent posts and tried a thirteenth on both map
  sizes. They covered all crests, dyes and directions, four sides of
  a post, map zoom, deleting a sign while browsing, reusing its slot
  and canceling a stale route. Taking down a sign leaves its two
  planks and lamp. R2 and undo cannot remove signed supports.
* Fourteen malformed snapshots were rejected. First signatures on
  older islands kept the original in a checksum-named archive.
  Tests introduced an archive collision, retried, rotated saves three
  times, enlarged an island from 128 to 256 and renamed the copy.
  The source island and turtle family survived. Across 11 existing
  save files, both ARM builds restored the same state, wrote identical
  island data and reopened without repositioning the player.
* A host and guest edited the same sign over TCP. Only one competing
  draft landed. The guest read the change, revised it, rejoined and
  removed it. Both copies updated, including the compass. This used
  local processes. Physical OTG play between two consoles remains untested.
* The first-night route reached six catches and Daybreak on 25 seeds.
  A separate four-seat simulation ran 14,848,000 ticks on 1,024 islands.

### Waymarks on Tekko

* [Menu timing](measurements/menu-5.1.csv) covered 64 title and 64
  settings moves per build. Title median went from 30.2735 to 7.6865 ms
  and p95 from 50.608 to 19.907 ms. Settings median went from 28.6085
  to 8.4325 ms and p95 from 49.637 to 20.207 ms. This measures an
  SDL event to presentation, excluding switch travel and scanout.
  Both menus kept all selections in order.
* [Display cadence](measurements/display-5.1.csv) covered 22 scenes,
  240 frames each. At the normal detail and native sync settings,
  5,276 of 5,280 presents took one scan. The four double scans occurred
  in the projector scene (2), Lodge (1) and sign village (1). The five
  new views gave 1,199 single scans in 1,200 frames, averaging 18.154 ms
  per interval with a 12.677 ms p95 paint time.
* [Moving views](measurements/paint-5.1.csv) compared color and depth
  with one and two render threads over 3,712 frames. Both machines
  passed, along with 200 resident close-ups. Festival had the largest
  p95 paint time at 14.967 ms. On each machine all 53 previous scenes
  kept their 5.0 hashes. A separate desktop-to-Tekko comparison found
  168 differing pixels out of 285,081,600 across 23 frames. The largest
  difference was 91 pixels in a stair descent.
* [Packaged route](measurements/tekko-5.1.csv) recorded 27,948 KiB
  peak RSS. At range 36, village p95 paint time was 14.075 ms. Across
  180 presents, standard detail gave an 18 ms median and 19 ms p95.
  High detail gave a 32 ms median and 38 ms p95. All 21 verification
  images matched the desktop.
* A 62-stage SDL controller replay built two posts in Haven, spelled
  MOON CAMP, tested R2 protection, tracked a post from the Atlas,
  walked home and reopened the save. The audio mix peaked at 21,667.
  Turtle Cove, Build Lists, Sky Crown, the Lodge and the Music Room
  passed on the same console using isolated saves. These tests drive
  the game through events without a person pressing the controls.

The installer passed 15 rehearsals and retained 5.0 in `pre-5.1`.
The installed game reached the title and returned to the launcher.
All 539 game and rollback entries passed verification. All 15
profile files kept their hashes.

## Lantern Watch 5.2

[See six handheld screens](measurements/lantern-watch-5.2.png) ·
[Watch both runs with game audio](measurements/lantern-watch-5.2.mp4) ·
[Find the controls](GUIDE.md#lantern-watch--52)

Independent builds produced the same `Lumenwild-5.2-Tekko.zip` with SHA-256
`74dbfaa6deec1f75b2c42172166bd9e46cbd5905be49a8047e42bb4c0f9308d9`.
The desktop suite printed 547 lines beginning with `PASS`. All 75
test programs in the main batch passed syntax checks with warnings
treated as errors. AddressSanitizer and UndefinedBehaviorSanitizer covered
28 programs with 182 passing checks. Under QEMU, 23 Cortex-A7 programs
passed 141 checks. The packaged game passed 24 more.

### Combat and contact

* Commands cleared three waves on every combination of four courts,
  four kits and two difficulties. Checks covered 5,040 arrivals and 192
  protected tiles. Players stood in the gates, including at double
  entrances. Across 54 approaches the warning lasted at least 14 ticks
  and the first hit came 16 to 69 ticks after arrival.
* Tests covered two travelers trying to repair at once, repairs through
  glass and stone, timeout, pause, focus loss, retry and stick override.
  Before the first swing Y opens the court selector. After R2 starts the
  ring Y eats a snack. Tests exercised both actions in order.
* Four villagers met the player in 960 one-block passages. Tests changed
  48 paths mid-walk, including closing doors and digging away the floor.
  Eight cases used a second seat. Mining stayed blocked under both feet
  during a step and released behind the walker.
* Wisps negotiated 3,024 approaches to walls, doors, lintels and water.
  All 4,800 returns on seven maps found a spot on the original island
  with five blocks of separation from the players. Knockback tests
  included grazing corners, glass, a second player and another wisp.
* Both ARM versions restored 11 isolated copies of console saves including
  ten older files. Each reproduced the same island data on write and
  reopened without moving an arrival. The first-night route earned
  Daybreak on 25 seeds. Four simulated seats ran for 14,848,000 ticks on
  1,024 islands. A physical link between two handhelds remains untested.

### Lantern Watch on Tekko

On the GA36-MB the game selected KMSDRM, OpenGL ES 2, ALSA, the built-in
gamepad and two terrain threads. The measured panel cadence was about
55.13 Hz. Native sync and standard detail stayed the defaults.

* [Display cadence](measurements/display-5.2.csv) covered 26 scenes at
  240 frames each. Of 6,240 intervals, 6,237 took one scan. One interval
  each in projectors, signs at dusk and Watch banks took two scans.
  The four Watch courts averaged 18.162 ms per interval with a 14.190 ms
  p95 paint time. The longest Watch paint took 25.083 ms.
* [Moving views](measurements/paint-5.2.csv) matched color and depth on
  each machine with one and two terrain threads over 3,968 frames and 200
  resident close-ups. All 58 previous scenes kept their 5.1 checksums
  on the handheld. Comparing the desktop with the handheld found 201
  differing pixels in 304,742,400 across 25 frames. For 126 pixels no
  channel changed by more than one level. The largest cluster was 91
  pixels in a stair descent.
* [Packaged route](measurements/tekko-5.2.csv) recorded 27,952 KiB peak
  RSS. Village p95 paint at range 36 was 15.419 ms. Over 180 presentations
  at each detail level, standard detail gave 18 ms median and 19 ms p95.
  High detail gave 32 ms median and 38 ms p95. All 21 verification
  images matched the desktop.
* [Menu timing](measurements/menu-5.2.csv) covered 128 ordered moves
  from SDL event to presentation, excluding switch travel and scanout.
  The title median was 7.369 ms and settings median was 7.650 ms.
* A controller replay ended standard play with 9 clears, 5 lights and
  one repair in 603 ticks. Eclipse ended with 12 clears, 6 lights and
  four repairs in 668 ticks. Four of 2,265 gameplay intervals exceeded
  1.5 scans. The mix peaked at 27,032. Waymarks, Turtle Cove, Build Lists,
  Sky Crown, Lantern Lodge and Music Room passed on the same console.
  These tests drove SDL events against isolated saves. The film uses
  the desktop replay and the six stills came from the console.

The installer passed 15 rehearsals, including rollback after replacing
the binaries and manifest.

On the connected GA36-MB, I retained 5.1 under `pre-5.2` and started
the installed 5.2 title through the stock launcher. The 6.64 second
check opened native 55.13 Hz video and audio, detected the gamepad
and returned exit code zero. The first post-launch file comparison
reported a mismatch. A fresh per-file comparison and a repeat of the
original check both matched all 547 expected files, including the
rollback. No files needed replacement. All 15 profile files matched
the pre-install checksums after removal of the temporary test tools.

## Moonwing Hollows 5.3

[See six scenes on the handheld](measurements/moonwing-hollows-5.3.png) ·
[Watch the trip with game audio](measurements/moonwing-hollows-5.3.mp4) ·
[Find the controls](GUIDE.md#moonwing-hollows--53)

Two builds produced the same `Lumenwild-5.3-Tekko.zip` with SHA-256
`17a26b15a33abf04467809c295f5ec04ba0ad5aa12298c3b01677e4d14f21da5`.
The desktop suite printed 560 lines beginning with `PASS`. All 77
programs in the main test batch passed syntax checks with warnings
treated as errors. AddressSanitizer and UndefinedBehaviorSanitizer covered
33 programs with 215 passing checks. A first emulation run reached a test
whose ARM executable was still compiling. Once the build finished, all
26 Cortex-A7 programs ran under QEMU with 161 passing checks. The
packaged game passed 24 more.

### Nine rooms and three colonies

* For all nine rooms, the route solver reached the goal from 400 possible
  stops with flower states. The test independently followed every move
  for four orientations, covering 1,600 solutions and 10,588 slides.
  Further runs earned nine gold medals, used undo, canceled resets and
  saved and reopened progress. The scout tests checked lines of sight,
  drill requirements and one drop for each of 13 timed harvests.
* A traveler followed route lights to all 18 mines in six archipelagos,
  cut through salt at different offsets, took the lenses, earned 54
  gold medals and walked back up each tunnel to the ferry.
* Old wide worlds gained rooms in separate slots. The original checksums
  stayed intact. Tests checked edits around the sites, offline crew,
  protected terrain and recovery. The two Cortex-A7 releases each opened
  copies of 11 profiles. The restored states and subsequent island bytes
  matched, with zero adjusted arrivals. The library test filled all 90
  slots and confirmed 2,238 durable checkpoints.
* Two processes over local TCP shared the puzzle, passed control,
  disconnected and rejoined. A stale turn failed and a repeated win
  paid once. Both owners kept independent copies. A separate stress run
  exercised four simulated seats on 1,024 islands over 14,848,000 ticks.
  Two physical consoles were not tested.

### Moonwing Hollows on Tekko

The GA36-MB ran KMSDRM, GLES2 and ALSA at 55.13 Hz. Automated SDL
events used the game input path with the native controller open.
These measurements do not assess physical button travel or thumb comfort.

* The first 63-stage run exposed a board idling at menu speed. After
  switching to the gameplay cadence and drawing the current rolling
  position, all 216 slide intervals and all 57 board intervals stayed
  within 1.5 display scans. The longest slide interval was 19.479 ms.
  Across 3,886 intervals including world transitions, six exceeded that
  threshold. The trip started in a new Haven, crossed by ferry, mined
  both walls, opened the lens, used undo, won three gold medals, saved,
  reopened and sailed home. The mixed audio peaked at 20,671.
* A timed repeat found a 369 ms interval on wide-world creation, 197 ms
  entering the slot preview and 206 ms reloading the island. Among 3,956
  consecutive in-world intervals, four exceeded 1.5 scans. The longest
  was 37.641 ms.
* [Display timing](measurements/display-5.3.csv) covered 31 controlled
  scenes. Of 7,440 intervals, 7,438 took one display scan. All 1,200 in
  the five new scenes took one. The highest paint cost there was 16.830 ms.
* [Moving views](measurements/paint-5.3.csv) matched color and depth
  between one and two terrain threads on each machine over 4,288 frames
  and 200 resident close-ups. All 62 returning scenes retained the
  handheld's 5.2 checksums. The desktop and handheld differed in 201
  color pixels across 25 frames out of 329,318,400 pixels total. For 126
  pixels the largest channel change was one level. All five new color
  checksums matched. Floating-point depth checksums differ between CPUs.
* [Packaged route](measurements/tekko-5.3.csv) matched 21 desktop captures
  byte for byte and recorded 27,908 KiB peak RSS. Village paint at range
  36 reached 14.143 ms at p95. Standard detail measured 18 ms median and
  19 ms p95. High detail measured 32 ms median and 39 ms p95.
  [Menu input](measurements/menu-5.3.csv) preserved all 128 selections
  in order. Press to presentation reached 19.394 ms p95 on the title
  screen and 21.677 ms p95 in Settings.
* The package passed live placement and damaged-save fallback. Handheld
  controller runs also passed Lantern Watch, Waymarks, Turtle Cove,
  Build Lists, Bell Run, Lantern Lodge and Music Room. The installer
  passed 15 rehearsals, including occupied, interrupted and damaged
  installations.

A private recovery archive preserved the 547 files from 5.2 and a
separate copy of all 15 profile files. With only the launcher active,
the update retained the previous release under `pre-5.3`. The installed
game opened the title with a disposable profile, detected the GA36-MB
controller and ALSA, then exited cleanly to the launcher. The launch,
five-second title check and exit took 7.0 seconds together. All 555
library files matched their expected hashes, including the rollback
copy, and the 15 original profile files remained byte-for-byte intact.
The temporary test folder was removed.

### Tekko release recheck

On 2026-12-17 the sibling Barrelwing checkout had advanced to `61728d5`.
Its new launcher failed the previous source checksum. Packaging now reads
the compatible launcher sources and assets from `378e415`. A clean build
and an in-place build both reproduced the 5.3 ZIP hash above. A mismatched
guide version failed packaging and left the last good ZIP intact.

All seven installed files matched the rebuilt manifest on the GA36-MB.
The existing installation was retained. The supervisor returned to the
launcher after each of these runs using disposable directories.

* The [16 rendering checks](measurements/tekko-5.3-recheck.csv) produced
  21 captures matching the desktop reference by SHA-256. Standard detail
  measured 18 ms median and 19 ms p95. High detail measured 32 ms median
  and 37 ms p95. Village at range 24 had the slowest p95 interval at
  20.774 ms. Peak recorded RSS was 28,396 KiB.
* The packaged playtest drove SDL events through placement, mining,
  rebuilding, crafting, storage, copy conflicts, damaged saves and reload.
  The motion run recorded three ore breaks, audio output and a successful
  reload. The controller was detected. These events do not test button feel.
* The installed game passed `--expedition` and `--lifecycle`, including
  both mines, the vault, three seals, dawn, six deeds, flight, a saved
  Dusk Rush loss, same-seed retry, victory and continued play on day four.

The sorted file checksums of all 15 profile files matched before and
after the tests. After cleanup the normal launch opened 5.3 with KMSDRM,
OpenGL ES 2, ALSA and the GA36-MB gamepad at 55.13 Hz.

### Illustrated 5.3 package

Adding the [first island guide](launcher/FIRST-ISLAND.md) and refreshing
the Tekko instructions changed the ZIP hash to
`afacea40c0d29143942422ef436d565f11d463cae89800650ce6b4d43a5ec711`.
All seven files under `lumenwild-v2` and their checksum manifest retained
the original bytes and file modes. An existing installation matching
that manifest needs no transfer. The guides and ten linked PNGs stay
outside the device folder.

All eleven repository screenshots matched the decoded RGB pixels of
the original 320 × 240 BMPs. Six came from the desktop verification
route that matched the handheld. The four Hollow scenes came from
`moonpad` and the Copperwood view in the README came from `polishtest`.

### Host regression rerun

The December 17 run produced 560 lines beginning with `PASS` across
two segments. The first process received SIGTERM during `hallpad`.
The second started with that entire test on a fresh profile and ran
through the final single-thread and dual-thread comparison. All 21
fresh desktop captures matched the Tekko BMP checksums.

The desktop game, server and tether were rebuilt. To avoid recompiling
every controller program, the run reused test binaries from the 5.3
build after comparing the C sources, headers, scripts and sound bank
against the checkout. The runs included all 90 slots, 2,238 durable
checkpoints, failed writes, recovery, local TCP and a serial bridge
over a pseudo-terminal. Two-console co-op remains untested.

<a id="controls-54"></a>

## 2026-12-17 · Lumenwild 5.4 · Learn to Play and Tekko controls

The initial build pass ran without the handheld. It covers Linux desktop SDL,
loopback networking and the ARM build. The title shows **5.4** and
**L1 Learn to Play**. Previous hardware results apply to their recorded
versions.

### Tekko package

Built with `bash launcher/package.sh` from an export of the staged game
and launcher sources. The desktop launcher check passed eight screens,
selection, library, tools and power with an empty library. The extracted
package passed all seven manifest checks and shell syntax checks. It
contains two offline guides and 15 screenshots.

| File | SHA-256 |
| --- | --- |
| `Lumenwild-5.4-Tekko.zip` | `a398cfb0fd014fcd7c509150495c88406933c4f6e68cf6800eef045eca10be62` |
| `lumenwild-v2/lumenwild` | `37373ace9f366406c6569cbe9abccd14b7907e02cf267cb1a27d374c24073076` |

### Controller and game checks

* `lessontest.c` exercises the 22 steps on a new wide Haven, verifies a
  mid-lesson save and resume, tests replay and pause, and checks that a
  compact Haven skips zoom in both directions. It follows 51 article
  links across the title and pause menus, including the floor puzzle
  ferry, build supplies, fishing, combat practice and Sky Trails.
  Opening an island link must leave the voxel checksum intact.
  The same check covers each of the eight Camp Tools destinations.
  A second shoulder press during the same Select hold must leave the
  zoomed atlas open.
* The SDL controller test in `sticktest.c` checks that B, X and Start stay
  on the button test screen. It verifies the latched Start label and
  Select + R1 match label before returning to calibration. `padcheck.c`
  now requires the twelve gameplay buttons and six axes. Stick clicks
  and the system button are optional.
* `lessonpad.c` runs the actual SDL game loop with a virtual controller
  from the title to Save and Leave. It moves and aims with both sticks,
  places and recovers a plank with the triggers, matches the material,
  crafts and equips ladders, takes a photo and starts an outing.
  The test reopens the island and reads back the inventory and photo.
  [Watch the host run](measurements/camp-lessons.mp4).
* Targeted controller runs passed for the pack, belts, plans, building
  lists, atlas, camera and save recovery. The controller scripts send
  Select and shoulder edges through SDL. The desktop verification runs
  matched on all 21 BMP files with one and two terrain threads.
  The host integration test passed with three peers, including two
  pseudo-terminal links. This was a targeted run of the regression suite.
* The ARMv7 hard-float standalone build used Zig 0.14.1 and SDL 2.32.10.
  The loader is `/lib/ld-linux-armhf.so.3`. The executable needs SDL2,
  libm and libc. The local preview ZIP uses `/home/player/lumenwild-learn`
  and `/home/player/.local/lumenwild-learn` for isolated testing. Its
  manifest and ZIP integrity passed. No console files were changed.

<a id="handheld-54"></a>

### 2026-12-17 · Tekko 5.4 preview on GA36-MB A23

The installed 5.3 game files matched the previous ZIP before testing.
All seven passed their manifest again after the preview launched. The
5.4 game binary matched the package hash above. The preview used
`/home/player/lumenwild-learn` and a separate writable profile under
`/home/player/.local/lumenwild-learn`. At the preview stage the normal launcher entry stayed
on 5.3. The subsequent installation is recorded below.

Both runs returned to the launcher and passed menu crafting and equipment
checks. All 21 BMPs matched the desktop 5.4 render by SHA-256 in each run.
Times below are frame intervals in milliseconds over 180 presentations
per detail setting. The linked files cover the separate 16-scene route.

| Terrain threads | Standard median / p95 | High median / p95 | Peak route RSS |
| --- | --- | --- | --- |
| [Two](measurements/tekko-5.4.csv) | 18 / 19 | 32 / 37 | 28,416 KiB |
| [One](measurements/tekko-5.4-single.csv) | 18 / 20 | 55 / 68 | 28,700 KiB |

Keep two terrain threads and standard detail for the 55.13 Hz display.
SDL used KMSDRM, OpenGL ES 2 and ALSA. The GA36-MB Gamepad had zero
missing required bindings. SDL reports stick buttons even though a
physical right-stick click is unavailable.

The ARM build of `lessonpad.c` with `LW_EVENT_PAD` drove the tutorial
through SDL in a disposable profile. All 22 steps passed, including
the Camp Tools photo route, and the test reopened the saved inventory
and photo. The normal 5.4 game then launched with the detected gamepad.

### Remaining hands-on checks

Use Settings → Y → Y to compare the printed buttons with Last Press.
Try releasing Select before L1 and in the opposite order while sprinting.
Check that neither shortcut changes belt slots. Test suspend while
holding Select and resume a lesson after a cold start. Physical comfort,
speaker quality and two-console co-op still need a hands-on session.

### Installed 5.4 and DOOM submenu · GA36-MB

A read-only check after launcher commit `f53a2dd` confirmed all eight
installed files against the handheld manifest. The local ZIP passed its
integrity check and every packaged file matched the same manifest.
The game executable still has the original 5.4 hash. The installed menu
now includes the four-game DOOM selector. The game volume reported
45.7 GiB available.

| Artifact | SHA-256 |
| --- | --- |
| Updated Lumenwild-5.4-Tekko.zip | `43f1cc07a79f89b9837b86bd0bcffa08d43cd9aed9f6ab9e387d009f9f7781cd` |
| lumenwild-v2/SHA256SUMS | `6f7f9f50e48c420b8a6f4c2f688bcf5a0fb6730be0716860ac460dbae37a5301` |

The library contains 26 emulated titles and four native DOOM entries.
The home submenu opens those same four profiles. Controller events on
the device exercised Back, wraparound and all four launches. See the
[gameplay and save checks](launcher/FREEDOOM.md) for the first maps.
FreeDM was tested solo.

The [26-game launch record](measurements/tekko-library-5.4.csv) comes from
the earlier synchronized three-buffer run on the handheld. This review
checked each saved PNG and recounted the core errors from its log.
All runs detected a controller, opened audio, captured a frame and exited
with code zero. Elapsed time includes startup and shutdown. Each test
stopped at a frame limit, so the capture can show a startup logo.

Prioritize God of War — Chains of Olympus and GTA — Vice City Stories.
Their captures show studio logos. Their logs contain 10 and 2 core error
lines respectively. Neither result establishes a gameplay failure.
For each, test past the intro into a controllable scene, measure frame
intervals during play, then save in an isolated profile and reload after
a fresh launch. Compare logs with the event timing before changing any
shared settings. Apply the same gameplay standard to the rest of the
library before claiming full coverage.

The attached system exposed only loopback as a network interface and
no USB role switch under /sys/class/usb_role. Direct OTG support remains
undetermined. Two physical clients and the M3 Pro workflow are still open.

### Physical PSP gameplay follow-up

Both titles progressed past the startup logos into interactive gameplay.
See the [PSP report and controls](launcher/PSP.md) and
[frame submission measurements](measurements/tekko-psp.csv).
Controller shortcuts saved and restored each test session across a fresh
RetroArch process. Native memory-stick saves remain untested.

The two title-specific override files on the GA36-MB matched the tested
configuration. A repeat installation passed. All 16 previously recorded
RetroArch configuration, save and state files matched their pre-install
hashes, as did the eight files in the home menu and Lumenwild manifest.
The ARM menu regression passed 30 entries and all four DOOM selections
under emulation. Other titles were not replayed during this pass.

## 2026-12-31 · Lumenwild 5.5 · Light and Shade

Corner shade comes from the eight cells around the open side of each face.
Upright faces follow the sun. Ground cover and shadows are drawn from the
island and its clock, so the save format (26) and wire revision (49) are
unchanged.

### 5.5 checks

* `shadetest.c` compares over 16,000 faces with a direct reading of their
  neighbours on two islands, grows cover on all four land styles and clears
  it under a plank, recovers the position of every shadowed pixel, and
  matches one and two terrain threads while moving and at rest.
* Moving the weather and sky setup into one function left all 21 reference
  pictures unchanged before the new effects were switched on.
* Private copies of all 11 islands from the two handhelds opened, drew,
  saved and reopened with the same terrain and clock.
* `test.sh` now compiles and runs independent suites together. Suites which
  share the TCP port still take turns.

### 5.5 on two Tekkos

GA36-MB A23, goodluckOS 0.0.1, standard detail, two terrain threads. Paint
time in milliseconds at range 36, 60 frames per row. All rows had a median
interval of one display refresh. The full tables are
[unit A](measurements/tekko-5.5-a.csv) and [unit B](measurements/tekko-5.5-b.csv),
beside a [5.4 run on unit A](measurements/tekko-5.5-before.csv) from the same day.

| Scene | 5.4 A mean / p95 | 5.5 A mean / p95 | 5.5 B mean / p95 |
| --- | --- | --- | --- |
| Camp | 9.5 / 10.9 | 10.3 / 11.9 | 10.4 / 12.1 |
| Night | 11.0 / 12.6 | 11.8 / 13.5 | 11.8 / 13.9 |
| Village | 11.8 / 13.9 | 12.6 / 15.0 | 12.9 / 16.2 |
| Storm | 12.4 / 13.5 | 13.2 / 14.4 | 14.5 / 15.5 |

The target is 16 ms at p95. The village on unit B missed it by 0.2 ms. An
earlier build reached 17.9 ms there in one of four runs. Single slow frames
of 17 to 26 ms appear in both versions and decide p95 in a row this short.
High detail slowed from a 32 ms median to 35 ms. Standard detail remains the
recommended setting. No long play session was run for this release.

## 2026-12-31 · Lumenwild 5.6 · Things in the Dark

Burrowers, spitters and brutes take over six of the night spirits' places.
Save format 27 and wire revision 50 add their state after the Hollows.

### 5.6 checks

* `darktest.c` checks the full warning before every blow, each counter
  (sidestep, lantern, plank floor, glass cover, Sunbrace, back attack), all
  three rewards, the first week's arrivals, dawn, danger nights, peaceful
  modes, damaged saves and the opt-in copy.
* Four older-style islands played for 36,000 ticks in total ended with the
  same state, terrain and random sequence in 5.5 and 5.6.
* Private copies of all 11 islands from the two handhelds kept their earlier
  save formats, terrain and clock after a 5.6 save.
* A simple bot that never dodges played nine days on each of four islands
  and was defeated between zero and four times.

### 5.6 on two Tekkos

Paint time in milliseconds at range 36, standard detail, mean / p95, from
[unit A](measurements/tekko-5.6-a.csv) and [unit B](measurements/tekko-5.6-b.csv).

| Scene | A | B |
| --- | --- | --- |
| Camp | 10.5 / 12.2 | 10.4 / 12.1 |
| Night | 11.8 / 13.5 | 11.9 / 13.3 |
| Village | 12.6 / 14.7 | 12.8 / 15.0 |
| Storm | 13.2 / 14.3 | 14.7 / 15.8 |

With all six creatures close by and three shots in the air, unit B painted
at 13.9 ms median and 14.3 ms p95. Six ordinary wisps in the same places took
13.0 and 13.6 ms. High detail with the creatures took 39 ms. No one has yet
fought them by hand on a Tekko, and co-op fights were not tested between
two consoles.

## 2026-12-31 · Lumenwild 5.7 · New Shores

Emberfall and Mirefen join World Select with their own ground, hazards,
landmarks, keepers and gifts. Save format 28 and wire revision 51 add the
land and each player's gift after the dark creatures' state.

### 5.7 checks

* `landtest.c` builds 48 islands and walks to the keeper, all four courts,
  the mine and every beacon without crossing magma. It also checks burns,
  peat, the steam lift, beacon costs, both gifts, drops, World Select,
  saving, copying and damaged records.
* Four older-style islands played for 36,000 ticks in total ended with the
  same state, terrain and random sequence in 5.6 and 5.7.
* Private copies of all 11 islands from the two handhelds kept their earlier
  save formats, terrain and clock after a 5.7 save.
* The Night Book printed a stray code name in the shield hint in 5.6. Fixed.

### 5.7 on two Tekkos

Paint time in milliseconds at range 36, standard detail, mean / p95, from
[unit A](measurements/tekko-5.7-a.csv) and [unit B](measurements/tekko-5.7-b.csv).

| Scene | A | B |
| --- | --- | --- |
| Camp | 10.4 / 11.6 | 10.4 / 12.0 |
| Night | 11.6 / 13.3 | 11.7 / 13.3 |
| Village | 12.6 / 14.6 | 12.7 / 14.8 |
| Storm | 12.9 / 13.8 | 14.2 / 15.0 |

The new lands at the same settings, median / p95:

| View | A | B |
| --- | --- | --- |
| Forge hall | 10.1 / 10.3 | 10.1 / 10.4 |
| Emberfall at night | 11.7 / 12.0 | 11.6 / 12.0 |
| Foot of the Hollow Oak | 13.8 / 14.2 | 13.7 / 14.1 |
| Mirefen at night | 11.8 / 12.3 | 11.7 / 12.3 |

Earlier runs of this build reached 17.6 ms p95 in the village. The test
script was asking the handheld whether it had finished every two seconds,
and each question cost the game a few milliseconds. The script now waits
before asking. Figures for 5.6 and older include that cost, so they are not
directly comparable with these. High detail takes about 40 ms at night.
No one has yet walked either land by hand on a Tekko, and the new lands were
not tested between two consoles.

## 2027-01-01 · Lumenwild 5.8 · The Underway

Seven rooms run from Glowdeep's east roost to the Delver's hall and a vault.
Save format 29 and wire revision 52 add their traps, gates, wins and gear.

### 5.8 checks

* `undertest.c` walks the rooms on 36 islands across all land styles, checks
  that they are sealed from caves and sea, and tries each trap, attack, gate
  and piece of gear. It also covers saving, damaged records and copies.
* A bot using only controller input crosses every trap without a hit, beats
  the Delver in about 40 seconds and leaves by the shortcut. It reacts
  perfectly, so this shows the fight is fair, not how hard it feels.
* Two processes over TCP: a guest sees a plank fall and return, opens the
  shortcut, lands the last blow, takes gear and keeps a working copy.
* Four older-style islands played for 36,000 ticks in total ended with the
  same state, terrain and random sequence in 5.7 and 5.8.
* Private copies of all 11 islands from the two handhelds kept their earlier
  formats, terrain and clock. The Underway could be added to copies of ten.
  The other has a music box, lanterns and an oven in the way.

### Faults found in 5.7 and fixed

* About 3% of Emberfall seeds raise the Frost Spire above Y33. Version 5.7
  saved those islands but refused to reopen them. Version 5.8 opens them.
* A guest who kept a copy of an island lost the keeper's gift in that copy.

### 5.8 on two Tekkos

Paint time in milliseconds at range 36, standard detail, mean / p95, from
[unit A](measurements/tekko-5.8-a.csv) and [unit B](measurements/tekko-5.8-b.csv).

| Scene | A | B |
| --- | --- | --- |
| Camp | 10.4 / 11.9 | 10.4 / 11.9 |
| Night | 11.7 / 13.3 | 11.7 / 13.5 |
| Village | 12.6 / 14.8 | 12.9 / 15.1 |
| Storm | 12.8 / 13.8 | 14.1 / 15.1 |

In the Underway, median / p95:

| View | A | B |
| --- | --- | --- |
| Crushers | 13.4 / 14.0 | 13.3 / 14.2 |
| Rockfall | 13.1 / 13.9 | 13.1 / 13.8 |
| Delver up close | 14.3 / 14.6 | 14.3 / 14.6 |

High detail takes 31 to 48 ms there. No one has yet played the Underway by
hand on a Tekko.

## 2027-01-01 · Lumenwild 5.9 · Polish

Save format 29 and wire revision 52 are unchanged from 5.8.
The full suite passed on this PC, and private copies of the 11 islands from
the two handhelds opened unchanged.

* `feeltest.c` checks that a brushed neighbor keeps half the mining work and
  that hopping between two blocks is never faster. It measures twelve
  materials: steps, hits, breaks and placing each stay within 2 dB. In 5.8
  they differed by up to 9 dB, and steps on stone were 16 dB below the music.
* With the old mining rule put back, four islands played for 36,000 ticks
  match 5.7 exactly, so mining is the only change to play.
* New sounds use a finished voice first. In 5.8 they overwrote voices in
  strict rotation.
* On unit A the shipped program played the quest from a fresh island to
  dawn, with restarts, and took no defeats. On unit B a test build of the
  same source crossed the Underway and beat the Delver on eight islands.
  Both were controller scripts, not people.

Paint time in milliseconds at range 36, standard detail, mean / p95, from
[unit A](measurements/tekko-5.9-a.csv) and [unit B](measurements/tekko-5.9-b.csv).

| Scene | A | B |
| --- | --- | --- |
| Camp | 10.3 / 11.8 | 10.4 / 11.8 |
| Night | 11.7 / 13.1 | 11.6 / 13.3 |
| Village | 12.5 / 14.5 | 12.7 / 14.7 |
| Storm | 13.0 / 13.9 | 14.2 / 15.3 |

## 2027-01-01 · Lumenwild 6.0 · Two Tekkos

Save format 29 and wire revision 52 are unchanged. The USB helper has a new
mode that outlives each game, and `party.py` runs the shared world and every
link from one command.

### Both handhelds in one world

Two physical Tekkos joined one world on a Linux PC, each on its own USB
cable. Each ran a test build of the game that works the real menus and then
plays by script, using only what the host sends. No people played.

| Scene | Result |
| --- | --- |
| Build | Each placed four planks and saw all eight. One mined a plank and the other saw it go. |
| Drop out | Unit B's game was ended without warning. Unit A saw it leave and carried on. |
| Return | Unit B rejoined with the same pack and world. |
| Fight | Both beat the Delver together in about half a minute and each took gear. |
| Broken link | The PC's end of unit B's link was killed on a busy night. Unit B was back in the world 3.6 seconds later. |

Frames came every 18.1 to 18.2 ms at the median and 20.6 ms or less at p95.
The display allows 18.1. A button press was visible after 36 ms at the median
and 54 ms at worst, over 16 presses. No gap between world updates passed
62 ms, apart from the broken link.

![Both players' screens in the hall, after the win and at night](measurements/together-6.0.png)

After installing, the shipped game on unit A joined a desktop game through
its own menus and the installed helper, built a wall and left. Both programs
ended with the same world.

A cable was not physically unplugged, and no Mac was tested.

### Checks on this PC

* `check.py` runs the helper through repeated visits, a killed game, no host
  and host restarts. It runs `party.py` against a pretend console with a
  refused login and four broken links.
* `duo.sh` plays the build, return and fight scenes with two complete
  programs.

### Paint time

Mean / p95 in milliseconds, solo, range 36, standard detail, from
[unit A](measurements/tekko-6.0-a.csv) and [unit B](measurements/tekko-6.0-b.csv).

| Scene | A | B |
| --- | --- | --- |
| Camp | 10.4 / 12.1 | 10.5 / 12.0 |
| Night | 11.7 / 13.5 | 11.7 / 13.6 |
| Village | 12.6 / 14.7 | 12.7 / 15.1 |
| Storm | 12.8 / 13.7 | 13.0 / 13.9 |

## 2027-01-01 · Lumenwild 6.1 · Clear View

Save format 29 and wire revision 52 are unchanged.

Fast still traces one ray for every four pixels. Each ray now keeps the
face it met. The three pixels between are solved from their neighbours: a
midpoint on one flat surface, or a test of the nearer face at an edge.

Pixels that differ visibly from a full trace, over 16 directions each:

| Scene | 6.0 | 6.1 |
| --- | --- | --- |
| Camp | 13.5% | 3.7% |
| Night | 8.5% | 2.1% |
| Village | 14.4% | 4.6% |
| Storm | 11.1% | 3.9% |
| Rooftops | 18.3% | 15.1% |
| Reef | 7.8% | 6.2% |

High views and the reef gain less. Distant texture there is finer than the
rays, and moving light on the seabed keeps its coarser samples.

![6.0 on the left, 6.1 on the right](measurements/clear-view-6.1.png)

### Paint time on two Tekkos

Mean / p95 in milliseconds, range 36, Fast, from
[unit A](measurements/tekko-6.1-a.csv) and [unit B](measurements/tekko-6.1-b.csv).
The display allows 18.1 and the median frame was 18.1 to 18.2 throughout.

| Scene | A | B |
| --- | --- | --- |
| Camp | 12.9 / 14.6 | 12.9 / 14.6 |
| Mountain | 12.7 / 14.9 | 12.8 / 15.0 |
| Cave | 11.7 / 13.6 | 12.0 / 13.7 |
| Night | 14.0 / 15.7 | 14.0 / 15.8 |
| Village | 14.2 / 15.7 | 14.3 / 15.7 |
| Storm | 14.5 / 15.5 | 14.9 / 16.0 |

The installed game was timed four more times. Six of its eight village and
storm readings at p95 were 15.5 to 15.9 ms. The other two were 16.8 and 17.0,
over the 16 ms target but inside one display frame.

In the Underway, ten of eleven views took 15.5 ms or less at p95. Standing
against the open Delver took 16.3. When a frame passes 14.2 ms, the distance
at which textures sharpen shrinks from twelve blocks towards three, and
returns when there is time. Edges are always solved. The player's own figure
is now drawn by both cores, and coarsely when a wall pushes the camera close.

`crisptest` compares the picture with a full trace, one core with two, and
a resting camera with a moving one.

## 2027-01-01 · Lumenwild 6.2 · Night Raids

Save format 30 and wire revision 53. An island without raids keeps its
earlier format. The first format 30 write archives the previous checkpoint
as `isleN.lw.pre61-<checksum>`.

### Nothing is lost

`siegetest` breaks walls of ten materials, doors and patched gaps, and
compares the base block by block after each raid. It also saves and reopens
in the middle of a raid and of the mending. The same suite runs clean under
AddressSanitizer and UndefinedBehaviorSanitizer. In `crewtest` a guest on a
real TCP link lights the fire, feeds it and ends the raid.

Two faults were found this way and fixed. A block could stay missing while
someone stood in its gap. A watchfire could not be placed by a player who
held cedar and no planks.

Private copies of the 11 islands on the two Tekkos opened, saved and
reopened unchanged. Raids were added to a copy of each.

### Balance

A script played 48 raids for each row. It never tires and never panics, so
read these as comparisons and not as what a person will score.

| Raids already held | No base | Walls | Walls and traps |
| --- | --- | --- | --- |
| 3 | 27 | 33 | 37 |
| 6 | 23 | 28 | 32 |
| 9 | 24 | 25 | 35 |

Differences of a few wins are within chance. Traps make the clear
difference late on. Walls alone do little by the ninth raid. No person has
played a raid yet.

### Paint time on two Tekkos

A base with 36 spikes, four dart posts and four crushers, in milliseconds:

| Scene | A median / p95 | B median / p95 |
| --- | --- | --- |
| Beside the fire | 13.2 / 15.1 | 13.3 / 15.3 |
| At the fire, six raiders | 14.6 / 15.3 | 14.7 / 15.4 |
| Outside, six raiders | 14.4 / 15.0 | 14.4 / 15.1 |
| Six raiders at arm's length | 15.2 / 15.6 | 15.4 / 15.8 |

Nine raiders at arm's length took 19.3 at first. Both cores now draw the
raiders and the traps, and at most six raiders are up at once.

Ordinary scenes match 6.1. In three runs on each unit, p95 in the village
was 15.9 to 16.6 and in the storm 15.5 to 16.1. Two runs of 6.1 on the same
day gave 15.5 to 16.6 and 15.4 to 16.8. Both versions sit at the 16 ms
target and sometimes just over it, inside one 18.1 ms display frame. See
[unit A](measurements/tekko-6.2-a.csv) and [unit B](measurements/tekko-6.2-b.csv).

The full suite passed in two halves, 504 checks in the parallel pool and 111 in
the part that shares a port.

## 2027-01-01 · Lumenwild 6.3 · Steady Steps

Save format 30 and wire revision 53 are unchanged. A player reported map and
picture glitches and movement that could be better. Copies of the nine
islands on unit B were walked by a script to find the causes.

Share of frames that moved over half a frame too far or too little, at the
Tekko's 55.13 Hz:

| | 6.2 | 6.3 |
| --- | --- | --- |
| Turning | 8.6% | 0.0% |
| Turning slowly | 3.0% | 0.0% |
| Walking | 3.4% | 0.2% |
| Walking while mining | 100% | 0.2% |

The camera used to skip ahead whenever the aimed block changed, and did not
glide at all while mining. Actions still use the player's exact aim.

Over 39,600 ticks of walking, stops with open ground ahead fell from 254 to
142. A later look at 140 of those found 137 walking diagonally into an
inside corner, where two blocks close the way.

![Before above, after below](measurements/smooth-steps-6.3.png)

The rims of glass fish tanks still looked ragged up close. 6.4 fixes that.

### Paint time on unit A

Five runs at range 36, p95 in milliseconds: village 15.4 to 16.0, night 15.6
to 15.9, and storm 15.6 to 15.7 in four runs and 16.9 in the fifth. The
installed 6.2 had one such slow storm in five runs as well (17.0), and 6.1
had one on unit B. The cause is not known. See
[one run](measurements/tekko-6.3-a.csv). Unit B was not connected.

The full suite passed on the released code: 505 checks in the parallel pool
and 111 in the part that shares a port.

## 2027-01-01 · Lumenwild 6.4 · Check-up

Save format 30 and wire revision 53 are unchanged. This release looked for
faults with memory checks on, using copies of the nine islands from unit B.

| Check | Amount | Result |
| --- | --- | --- |
| Random buttons, eight runs | 141,000 presses, up to 47 pages a run | no fault |
| Damaged saves | 31,337 | all refused, none changed |
| Undamaged saves, as a control | 838 | all opened |
| Garbled orders to a host | 4,620,000 | world always valid |
| Garbled updates to a guest | 5,769,000 | no fault after one fix |

The fix: a guest took a companion's mining counter without a range check. It
is now held in range on arrival. Messages carry a checksum, so this needed a
broken partner. The compiler's deep analysis reported nothing.

`mashtest` keeps a shorter form of these checks in the suite.

Seventy seconds of walking on unit A kept memory at 14 MB with no slowing.
The first frame after an island opens takes about 50 ms. Every page tried
opened in under 11 ms.

Storm runs on the Tekko were sometimes 1.3 ms slower than others, since 6.1.
Timers inside the frame caught one: the rain. Each drop climbed the column of
blocks above it, which is slow when memory happens to be laid out badly. It
now asks the height map. Rain and snow on nine islands, 24 frames each, match
the old picture exactly.

| Storm on unit A, range 36 | Slow runs | p95, ms |
| --- | --- | --- |
| Before, 6.2 to 6.4 drafts | 6 of 22 | 15.4 to 17.2 |
| After | 0 of 12 | 15.1 to 15.5 |

In the same twelve runs night p95 was 15.5 to 16.1 and village 15.7 to 16.3.
Three village runs and one night run were over the 16 ms goal. That is no
change from 6.3. See [one run](measurements/tekko-6.4-a.csv).

Painting the hand on both cores was tried and dropped. It gave the same
picture but saved 0.3 ms at most and nothing in the village.

![Tanks before above, after below](measurements/fish-tanks-6.4.png)

The full suite passed on the released code: 508 checks in the parallel pool
and 111 in the part that shares a port.
