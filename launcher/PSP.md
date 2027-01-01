# Tekko One PSP controls and performance

These settings target **God of War – Chains of Olympus** and **Grand Theft
Auto – Vice City Stories** on the GA36-MB. The games run through RetroArch
1.22.2 and PPSSPP with the ARM JIT, OpenGL ES 2.0 and Mesa on the Mali-400.

## Playing and resuming

Use the left stick to move and the D-pad for discrete commands. The
physical south button is PSP Cross, north is Triangle, west is Square
and east is Circle. In Vice City Stories, use Triangle to enter a vehicle,
Cross to accelerate and Square to reverse. In Chains of Olympus, Square
and Triangle attack and Cross jumps.

* **Hold Select and tap R2** to save a snapshot. Release R2 first.
  Wait for the saved confirmation before exiting. Compression and card
  writes take time. A new snapshot replaces the current slot for that game.
* **Hold Select and tap L2** to load. Unsaved progress since the snapshot
  will be lost. Load only after the game's startup screens appear.
* Select can also pause God of War or cycle GTA's camera. If the saved
  scene opens paused, choose Continue with the south button.
* Keep using the games' own saves at checkpoints. Emulator snapshots
  depend on the emulator version. The installed default uses a separate
  file for each title under `HOME/.config/retroarch/states/psp/PPSSPP/`.
  The emulated memory stick lives under `HOME/.config/retroarch/saves/psp/PPSSPP/PSP/`.

## What changed

The shared controller profile mapped the left stick to D-pad directions
and had keyboard-only state commands. The two game overrides turn off
analog-to-D-pad conversion and bind the two state commands while retaining
Select as the modifier. No ROM edits, cheats, CPU clock changes, display
driver changes or replacements of shared configuration are required.

For another matching console, stage `psp-controls.sh` and `psp-controls.cfg`
together. Run the script through the authorized console shell while idle.
It checks for each game and refuses conflicting overrides. To roll back,
remove only the two matching game-specific `.cfg` files it created under
`HOME/.config/retroarch/config/PPSSPP/`. Leave `PPSSPP.opt` and the save
folders intact. The dedicated Lumenwild package does not install these
overrides.

## Hardware test boundaries

The tests used a separate RetroArch profile, writable test directories,
the existing CSOs and the installed core. Button and axis events entered
through the GA36-MB input device. The test captured actual frames from the
graphics driver and observed the game after a fresh emulator process.
No test state was copied into the player's profile.

* **Chains of Olympus** reached the Shores of Attica. Movement, jump,
  attack and a hit counter were visible. A shortcut save during combat
  loaded in a fresh process, resumed from pause and allowed another hit.
* **Vice City Stories** reached Soldier, mounted and drove the bike, opened
  the map, entered a Patriot and drove out through the base gate. The
  shortcut save restored the bike at the fence with the mission objective.
  Reversing and steering worked after load. The longer drive ended in an
  arrest before mission completion.
* Neither title reached a native save point in this run. The PSP memory
  stick save/load paths remain unverified. The tests do not establish end
  to end playability, physical button feel or audible quality.

### Reading the measurements

The [timings](../measurements/tekko-psp.csv) use monotonic timestamps
recorded after successful DRM page-flip submissions. The count may include
duplicate frames. A submission is not a guarantee of a unique image or a
completed scanout. Reported intervals include the overhead of lightweight
timestamp logging. The test did not take screenshots during timed inputs.
The [analysis script](psp-timing.py) accepts a file of timestamps in seconds
for each run. Results describe short samples, not sustained performance.

* **groute** and **gtapad** cover walking toward the bike, mounting and
  accelerating over approximately 11 seconds, before and after the controls
  override. **glight** and **grfast** are experiments on that same route.
* **gta-** runs start mounted near the fence. They use reverse, a wait,
  acceleration and another wait for about 15 seconds. The integer HUD
  clock provides a rough second measure of progress, with one in-game
  minute per clock tick. The route and clock are different from the CPU
  time spent rendering a frame.
* The other runs start in the opening fight and repeat a nine-second
  sequence of movement, attacks, jump and guard inputs. Fixed wall-clock
  inputs can reach different points in a combo at different emulation speeds.
* **base** uses stock core options. **light** disables frame duplication
  and 16x anisotropic filtering. **one** and **two** add fixed frameskip
  of one and two. **low** adds a 222 MHz emulated clock to **one**.
  **fast** uses **one** with automatic frameskip. **skip** disables buffer
  effects on top of **light** and produced black frames. PPSSPP also logged
  an incompatibility warning. Discard that result for gameplay.
* **gta-safe** disables anisotropic filtering and uses Safe resolution
  for effects. **gta-safe1** adds one skipped frame. **gta-adaptive** also
  enables automatic frameskip. **gta-native** uses the safe settings with
  duplicate rendering off.

### Decision

Keep the stock core settings. At the bike, the base and safe runs advanced
from 07:20 to 07:25 in about 15 seconds. Skipping one frame advanced
to 07:31 but cut submission rate from 19.56 to 10.22 per second. The
same inputs tipped the motorcycle over. The short trials do not support a
general improvement without a tradeoff. In the fight, removing anisotropic
filtering and duplicate rendering changed 8.11 to 8.39 submissions per
second. Neither result is smooth enough to recommend the game on this
hardware. The black-screen result rules out bypassing buffered effects
in this scene. The remaining slowdown needs profiling of the emulator
and graphics driver to separate CPU and GPU costs.

The original disc-open and thread warnings were followed by playable
scenes. No evidence links those messages to failure to start a game.
The disc images remain read-only. No original emulator files were replaced.

## Measuring emulation speed on the GA36-MB

The follow-up runs in [tekko-psp-speed.csv](../measurements/tekko-psp-speed.csv)
use PPSSPP's display counters inside the running game. The earlier CSV
measures display submissions only. In the new stock GTA run, 302 PSP
vertical intervals passed in 10.345 seconds. At a nominal 59.94 intervals
per second that is 48.7% speed. The game clock advanced from 07:07 to
07:12. The core counted 151 flips while the frontend submitted 301 frames.
Counting those submissions as gameplay frames would nearly double the
apparent frame rate.

Each run starts by loading a **private QA snapshot** in a fresh instance
of the installed emulator. The fight sequence uses movement, light and
heavy attacks, jump and guard. The GTA sequence starts on foot, walks
forward for 900 ms, waits one second, presses Triangle for 220 ms, waits
four seconds, accelerates for 1.4 seconds, then waits two seconds. Input
time is fixed in wall seconds. Different rates change the route, combo
and amount of scenery drawn. Check the actual scene before comparing.
These are short exploratory trials, one sample per condition.

* **clean** uses the shipped options. **clean1**, **clean2** and **clean3**
  turn off duplicate rendering and 16x anisotropic filtering, then skip
  one, two or three frames per rendered frame. Buffered effects stay on.
* **mhN_K** uses the latter settings with K frames skipped and requests
  N MHz from the PSP guest through the core options callback. The final
  measured clock in Hz is in the CSV. Guest underclocking changes how much
  work the game can do between vertical intervals. A high counter rate
  alone cannot prove that animation or input advances normally.
* Core flips are PPSSPP counter increments. Submits are successful DRM
  page flip requests. Neither counts unique images at the panel. The
  95th percentile uses nearest rank over gaps between submissions.
* EmuThread ticks sum user and system CPU ticks from /proc around the
  input sequence. The CPU interval includes a little more time than the
  interval between the first and last submissions. The PC sample counts
  group instructions by mapping across the process. Anonymous executable
  regions can contain JIT code. Other libraries account for the remainder.
  Sampling is approximate and measures CPU activity, not GPU occupancy.

### Running the probes

Use `sh launcher/psp-probes.sh /path/to/ppsspp_libretro.so build-dir`
on the host with ZIG set to the Zig executable. It checks the backed-up
core's hash, builds two ARM libraries and checks their exported names.
Discard measurements made with an unrestricted preload. Zig's runtime
can otherwise interpose its own memory functions. The final build exports
only the two presentation hooks and, separately, the core option callback.

For an idle development unit, stage the probes under a fresh private
`/tmp/kt54` with a player-writable `session` directory. Keep HOME,
XDG_CONFIG_HOME, XDG_CACHE_HOME, configuration, saves and states isolated.
Set LD_PRELOAD to the absolute path of lean.so **only for the test RetroArch
process**. Load the stock core directly except for guest clock experiments,
which load probe_libretro.so with PSP_TEST_MHZ set. That library links to
the installed core. The sampler uses SIGPROF and ITIMER_PROF on ARM Linux.
Never preload either library into the launcher or an existing session.

1. After state load, request a screenshot by creating session/read and
   wait for it to disappear. Inspect session/view.ppm. This targets the
   640 by 480 framebuffer. Keep screenshots outside the measured interval.
2. Record the EmuThread row from /proc/PID/task/TID/stat with fields
   1, 2, 14 and 15 into RUN-cpu. Truncate session/profile in place, note
   the line count of session/flips and exercise the game.
3. Copy only new lines of flips to RUN-data. Append the second thread row
   to RUN-cpu. Copy profile to RUN-prof and /proc/PID/maps to RUN-maps
   before exit. Capture another screenshot and verify the scene.
4. Run `python3 launcher/psp-speed.py RUN-data`. Keep states, mappings,
   screenshots and game files private. Stop the QA process before removing
   the test files.

### Findings and limits

God of War at stock settings spent 308 of 1,113 CPU samples in Mesa
Gallium and 292 in PPSSPP itself. With three skipped frames, EmuThread
used 884 CPU ticks in roughly 9.3 seconds and speed reached only 35.9%.
Reducing the guest clock to about 33 MHz with two skipped frames brought
the timing counter to 85.9%, but both captures showed the attack tutorial.
This run fails the gameplay check. It remains in the table to show why a
counter alone is misleading. The 45 MHz trial reached combat but delivered
only 5.2 core flips per second with a 253 ms 95th percentile submission gap.

In GTA, going from stock to three skipped frames cut Gallium's share
from 282/1209 to 149/1211. Anonymous executable mappings rose from
333/1209 to 596/1211. With that setting EmuThread used 943 CPU ticks in
about ten seconds and core flips fell to seven per second. Rendering less
leaves substantial CPU work. A source build with matching symbols would
help separate guest JIT execution, vertex decoding and graphics command
processing before changing the engine. No tested preset qualifies as
smooth full speed. Keep production options unchanged.

## Custom PPSSPP cores for the Tekko

The installed binary contains build paths for PPSSPP v1.20.4. Keep it
installed. None of the custom builds demonstrated sustained full speed
or an overall performance advantage in the two short routes.

### Rebuild the version-matched candidate

Use a clean checkout of [PPSSPP v1.20.4](https://github.com/hrydgard/ppsspp/tree/v1.20.4)
at fa50bb1976065c4f8b1b47af227d367fe9771555. The build runs on Linux with
the Arm GNU 14.2.Rel1 arm-none-linux-gnueabihf toolchain on PATH, GNU
Make, binutils, host development headers for X11, EGL, Khronos and GLES,
and the ARM libraries from the device backup. Inside that checkout run

```sh
git submodule update --init --depth 1 ffmpeg libretro/libretro-common \
    ext/armips ext/glslang ext/SPIRV-Cross ext/rapidjson ext/miniupnp \
    ext/zstd ext/cpu_features ext/rcheevos ext/libchdr ext/lua \
    ext/freetype ext/nanosvg ext/aemu_postoffice ext/OpenXR-SDK
```

From LumenWild, run
`bash launcher/build-ppsspp.sh "$PPSSPP" "$TEKKO_ROOT/usr/lib" "$OUT"`.
This applies the stable patch in the dependency checkout and leaves the
source changes there for inspection. It creates the core and a separate
vertex test executable locally. It does not install either artifact.
The actual tested core's SHA-256 was
`15f04c66cc43af96f67b5c7145f395efb902faf89f576ed26d8d5d078c25780b`.
A second full build using the script differed by three timestamp bytes.
The vertex test executables matched byte for byte.

The ARMv7 libretro Makefile selected a different architecture name from
the one used by its JIT source list. The script selects arm explicitly
and points FFmpeg to its armv7 hard-float build. It targets Cortex-A7,
NEON/VFPv4 and GLES2. The link map exposes the four timing counters
needed by the probe. For testing the private core, compile psp-meter.c
with PSP_METER_CORE defined as the quoted absolute path to that core.
Use the same restricted export list as in psp-probes.sh.

### Hardware checks

The GTA ARM pair loop loaded four halfwords beginning at X and stored
four floats beginning at X, although the last vertex ends at Z. Starting
at color instead keeps both transfers within the vertex. The stable
patch also corrects a left shift in RGB5551 expansion to replicate the
high bits into the low bits, as PPSSPP's scalar conversion does. The
God of War decoder combines two UV conversions and retains the odd tail.

On the GA36-MB each decoder passed 1,032 comparisons with inaccessible
pages immediately after input and output. The unmodified reference had
padding and GTA colors were checked against the scalar routine. Four
alternating timings over 1,024,000 vertices each measured 51.10–51.19
versus 47.31–47.34 ns/vertex for GTA and 23.63–23.67 versus 23.25–23.67
for God of War. These isolated timings do not predict whole-game speed.

### Comparing the builds

[Physical results](../measurements/tekko-ppsspp-builds.csv) use the same
routes and private starting snapshots as the stock runs. The **stable**
rows are the version-matched build. A numeric suffix adds the corresponding
clean frameskip profile described above. The **custom** rows are upstream
cff8ff8fc30f6402ce731dc8cd92848865925974 with the decoder changes and
counter exports. **tuned** adds the frontend changes in
[the upstream patch](ppsspp-tekko.patch), avoiding repeated stereo
requests in flat mode and queries for unavailable full-disc caching.
The unsupported video-view messages disappeared. One additional GTA
tuned3 run was excluded because the sample validator rejected the probe
filename. The newer ARM IR compiler was slower on these routes, especially
with frame skipping. These builds differ in other ways too, so the tests
cannot attribute the entire gap to the compiler.

The stable build reached 13.3% in combat and 47.6% on the bike, compared
with 13.85% and 48.71% for the installed core. Skipping three frames gave
36.34% and 92.54% with 5.44 and 6.93 core flips per second respectively.
The bike tipped on the latter route. EmuThread accumulated 942 ticks
over roughly ten seconds. CPU work remains a limit even with much less
drawing. None of these single runs establishes performance parity.

Both games wrote fresh RetroArch snapshots under the private profile.
After stopping and launching each game again, the saved fight and mounted
bike scene returned. The bike clock read 07:11 at capture and 07:12 in
the resumed scene. Immediate in-session screenshots still showed saving
overlays, so only restart-based reloads are confirmed. Native checkpoint
saves, audio quality and long-session stability were not validated.
The original emulator hash, shared options and launcher manifest passed
after testing. The temporary profile and cores were removed.

## ARM JIT and graphics command experiments

The fourth argument of `build-ppsspp.sh` selects a variant. The default
`stable` preserves the version-matched decoder build. `fast` adds the
ARM JIT, command loop and DrawSync patches. `qa` adds a test-output
handler to fast. The physical final runs used qa, SHA-256
`564a23116566882e97a7c546ab8145d8c1390fecfde7e79586f1c77933b4fa54`.
Reapplying the patches to the v1.20.4 index reproduced the source and
the incremental rebuild matched that binary byte for byte.

* Linked ARM blocks branch to the timeslice exit only when the preceding
  downcount requires it. Constant and identity operations avoid redundant
  register work after guest cycle accounting. Block linking and register
  allocation still honor the emulator's existing settings.
* The graphics loop keeps its cursor local across ordinary state writes,
  publishes it before flushes and callbacks, then rereads it so list
  jumps and returns take effect. Repeated vertex and index address
  commands must execute even when the command word is unchanged.
* The control and optimized builds both returned identical incorrect
  statuses in three DrawSync polls after a break and queue insertion.
  A paused list's stored PC can equal its stall address, and a newly
  inserted list may not have started. The fix distinguishes interrupted
  work from a pending head and uses the existing engine stall state for
  the latter. The fixed run matched all 2,529 expected bytes.

### Physical regression tests

Use the pspautotests submodule at 4374348477b425f48f99c8fd58a853c439f78acd.
Run each PRX in [the test results](../measurements/tekko-psp-autotests.csv)
with a fresh isolated RetroArch process and the qa core, ARM JIT enabled.
Set TEKKO_PSP_TEST=1 only for these tests and redirect descriptor 3 to
a new file named after the PRX with extension .out. The test handler
writes the guest's debug output to this descriptor. Keep this variable
unset during games. Compare with
`python3 launcher/psp-check-output.py "$PPSSPP/pspautotests" "$CAPTURES"`.
Seven tests matched exactly. The icache and lsu tests each emitted one
extra final newline. The checker permits this only for those two tests.

### Gameplay results

In [the timing data](../measurements/tekko-psp-jit.csv), control used
the stable decoder core. Jit changed only ARM compilation. Fast added
the command loop and dormant test output handler. Final also fixed
DrawSync. The suffixes 1 and 3 use the earlier fixed frameskip profiles.
Each row is a single 9–11 second observation on the GA36-MB. These small
differences do not establish a repeatable speedup.

| Route | Control speed | Final speed | Final flips/s | Final p95 submission gap |
|---|---:|---:|---:|---:|
| Chains of Olympus combat | 13.34% | 13.75% | 8.24 | 132.0 ms |
| Vice City Stories bike | 46.79% | 47.61% | 14.27 | 59.6 ms |

The fastest GTA timing trial reached 93.23% with 6.99 flips/s and a
191.3 ms p95 gap. The bike tipped during that route. With one frame
skipped it reached 81.62% and 12.18 flips/s. Three skipped frames in
combat delivered only 36.38% and 5.45 flips/s. The earlier installed
core measurements of 13.85% and 48.71% remain slightly higher than
the final candidate at default settings. Keep these changes in QA.

Both new private snapshots loaded after stopping and relaunching RetroArch.
The combat tutorial and mounted bike scene returned. The GTA clock advanced
from 07:12 to 07:13. These checks cover emulator snapshots only. The
installed core hash, shared options and launcher manifest matched after
the run. The test profile and temporary cores were removed from the device.

### Physical render and ARM profiling

Use the same clean source and sysroot as above. The fourth argument to
`build-ppsspp.sh` selects `trace` (QA with timers) or `armload` (timers
plus the ARM changes). Use `trace` as the third argument to `psp-probes.sh`
for either core. Only preload its lean.so in the private QA session with
the test core at /tmp/kt54/ppsspp_libretro.so. Record flips, render and ops
as RUN-data, RUN-render and RUN-ops. Keep the ARM GNU tools on PATH and
pass the RUN-data paths to `python3 launcher/psp-render.py`. Short sessions
avoid wrapping the 32-bit cumulative microsecond counters.

[Timing results](../measurements/tekko-psp-render-speed.csv) and
[render scopes and instruction counts](../measurements/tekko-psp-render.csv)
cover 16 short runs on the physical GA36-MB. Each game resumed the same
private snapshot with scripted gamepad input for combat or motorcycle riding.
The test used the default options unless specified below. No frameskip was
added. Single runs and instrumentation overhead limit comparisons.

| Scene | Trace speed | ARM trials | Two frames in flight | Best trial |
|---|---:|---:|---:|---:|
| Chains of Olympus | 13.11% | 13.52%, 13.49% | 13.28% | 13.58% orphan |
| Vice City Stories | 46.25% | 48.24%, 47.90% | 47.92% | 54.04% streamnd |

In combat the render task occupied 9.03 s of 9.29 s. Queued uploads took
4.00 s and 24,324 draw commands including vertex setup took 3.84 s. The
emulation thread spent 3.06 s waiting for frame reuse. On the bike these
times were 6.61 s of 10.32 s, 2.11 s, 3.54 s and 3.91 s respectively.
Draw and upload are nested within render, while waits overlap across threads.
Wall time includes driver stalls and scheduling. It cannot isolate GPU cycles.
Counts cover completed scopes, so a task can cross a measurement boundary.
Direct GLMemory flushes are outside the upload counter. No measured readback
or explicit flush wait occurred. The unused swap callback says nothing
about frontend presentation cost.

* Orphan allocated fresh storage before subdata. Stream replaced the live
  buffer with one glBufferData call. Combat uploads took 4.35 and 4.11 s.
  Both experiments were discarded.
* Pair used the ARM candidate with two frames in flight instead of three.
  Shortening the queue gave no speed benefit. Repeat used the ARM candidate
  with the original queue depth.
* Nodup and the nd suffix disable duplicate frames. On GTA this alone
  raised core flips from 13.86 to 15.78 per second while submissions fell
  from 27.82 to 15.78. The p95 submission gap rose from 63.9 to 97.1 ms.
  Submission gaps include duplicates, so they cannot measure unique-frame
  pacing across these modes.

SIGPROF sampled active generated ARM code at 10 ms process CPU intervals.
Each sample records the relative code offset and instruction word. Capture
includes the edges around the first and last timed submission. LDR accounted
for 40/170 and 54/274 samples respectively, including reads from r10 at
offsets 16, 20 and 116. These counts show where execution was interrupted.
They cannot measure instruction latency. The ARM trial folds same-register
equality branches while retaining delay-slot rules, and avoids a new cached
pointer for zero-offset delay-slot accesses. GTA LDR counts fell to 41/282
and 39/286. Combat still showed 40/163 and 42/181. Neither game established
a default speed advantage over the previously measured installed core.

The ARM candidate matched the previous nine physical test outputs including
the two known extra newlines. Keep all variants in QA.
Both private emulator snapshots reopened after separate process restarts.
The combat tutorial returned and the bike remained mounted at 07:13.
This did not exercise the games' own save menus. The installed core hash,
shared options and launcher manifest matched. Temporary profiles and
binaries were removed and the launcher was active at cleanup.

### Vertex transfers and graphics commands on the GA36-MB

[Route timings](../measurements/tekko-psp-vertex-speed.csv) and
[upload traffic](../measurements/tekko-psp-traffic.csv) cover the same
fight and motorcycle inputs. Controlv is a fresh run of the armload build.
The row suffix vertex identifies an intermediate trial with within-stream reuse and attribute
filtering. Dirty also copied data to a shadow buffer for comparisons.
Rotate and confirm are two runs of the final candidate. The nd suffix
disables frame duplication on GTA. All other settings were unchanged.

| Route | Control | Rotate | Confirm | p95 submission gap, control → trials |
|---|---:|---:|---:|---:|
| Chains of Olympus | 13.11% | 13.94% | 13.98% | 139.6 → 128.6, 128.8 ms |
| Vice City Stories | 47.65% | 49.86% | 48.31% | 67.7 → 65.1, 65.7 ms |

**How the candidate works**

* A 256-entry table per stream type suggests previous offsets. A hint is
  usable only when the entire earlier range precedes the latest allocation
  in the current CPU buffer and every byte matches. The decoder still runs.
  No memory addresses or hashes are trusted as proof of identical data.
* Empty streams skip the upload. Inside one pass, a buffer change invalidates
  the vertex layout cache. For non-indexed GLES2 draws an integral stride
  offset can be expressed through the first vertex. Indexed draws require
  the exact base offset for layout reuse.
* For queued push streams of at least 128 KiB with capacity up to 4 MiB,
  compare 4 KiB regions against the last upload for that GL buffer. Send
  consecutive changed regions together. After consuming a closed stream,
  swap the staging allocation with its reference on the render thread.
  Direct flushes, mappings and other writes invalidate the reference.
  Allocation failure falls back to sending the whole stream. The extra
  reference costs memory. Combat RSS samples were 174320 and 175476 KiB,
  compared with 168208 KiB in the first within-stream trial.

The final combat runs avoided about 56% of accounted vertex and index
bytes. Draw scope time fell from 52 to about 46 ms per core flip and
queued upload time from 56 to 49 ms. Smaller updates increased upload
calls from four to about eight per flip. GTA avoided 18–19% with defaults,
but upload time stayed near 15 ms per core flip. With duplication off,
the final candidate reached 54.05% and 16.2 core flips/s. The copy-based
trial reached 55.01% in that mode but fell to 47.20% with defaults.
These short observations do not establish a sustained speedup over the
installed build. No variant was installed.

**Reproducing the checks**

Use `vertex` as the fourth argument to `build-ppsspp.sh` for the final
rotation build and `trace` as the third argument to `psp-probes.sh`.
Capture session/traffic as RUN-traffic alongside RUN-data and RUN-render.
Run `python3 launcher/psp-traffic.py RUN-data ...` and
`python3 launcher/psp-speed.py --timings-only RUN-data ...`.
The timing export omits PC breakdowns for every run because a sample in
the GTA repeat landed in the meter. The normal profiler still rejects
such captures. The control has no traffic extension, hence blank fields.
Reuse is avoided bytes divided by transmitted plus avoided bytes within
the instrumented paths. Direct flushes are outside this accounting, and
producer and consumer activity can cross the interval boundaries.

The full forced ARM rebuild differed from the tested binary only in the
embedded compilation time. The handheld passed 1,032 guarded decoder
comparisons per title. All nine physical autotest results matched the
previous checksums. Both private emulator saves reopened after complete
process restarts. Native game saves were outside this test.

For [the separate visual check](../measurements/tekko-psp-frames.csv),
set `TEKKO_FRAME_CHECK=1` with the trace meter, reload the same private
snapshot and touch session/read once per capture. After the marker clears,
hash all 1,228,800 bytes of session/frame.rgba and log session/frame.count.
These are full 640×480 RGBA reads before EGL swap. The guest counter
is read after glReadPixels while emulation can advance on another thread.
Only identical hashes prove equal images. The counter alone cannot
establish that both reads sampled the same frame.

Each build captured 48 frames per title. At all 21 shared guest counts
in the combat tutorial and all 38 on the bike, the full image hashes
matched. Some tutorial frames repeat. Other counts were unpaired and
these checks cannot rule out errors in other scenes. The installed core
hash, shared options and launcher manifest passed verification. The
temporary QA profile and test binaries were removed with the menu active.

### GLES2 shader and framebuffer trials

The physical GA36-MB ran the same private combat and motorcycle snapshots.
[Timings](../measurements/tekko-psp-pixel-speed.csv) use game flips and
guest vcounts. [Command counts](../measurements/tekko-psp-pixels.csv)
are deltas across the same timed submissions. The refgpu rows used the
previous rotation build without command counters. Shade added the counters.
An early refgpund sample overlapped a USB transfer and was rerun alone.

The combat control submitted 4,914 render passes across 78 core flips.
A separate trace of one combat frame identified six raster copies for
sampling the current target and 21 block transfers through DrawPixels.
On the motorcycle route 38,797 of 39,537 draws had blending enabled
and 33,521 used fog shaders. These counts describe submitted work.
A blended draw can be occluded or cover very few pixels. The counters
cannot measure fragment invocations, overdraw per pixel or GPU time.
The Mali-400 GLES2 context did not advertise EXT_disjoint_timer_query.

**Experiments and scope**

* Pixel adds a separate shader key for unmasked, nonzero-reference alpha
  comparisons without color tests. It uses the clamped nearest texel
  index to compare against the byte reference in the shader. This removes
  the dependent test texture read. The original lookup remains for masks
  and combined color tests. The presence of a test sampler declaration
  is tracked separately from an actual fetch. Specialized texture shaders
  also stop requesting the unused texture multiplier uniform.
* On GLES2 the command processor rejects empty scissor draws and draws
  that cannot change color, depth or stencil. The clear path restores a
  known scissor rectangle after a temporary change. Neither the rejected
  draws nor partial clears occurred in the measured scenes. The measured
  speed changes cannot be credited to either optimization.
* Fb limits fog interpolation to RGB and replaces the self-texture raster
  pass with glCopyTexSubImage2D for distinct, matching-scale, single-sample
  RGBA attachments with the entire rectangle in bounds. The texture
  binding is restored. The original route remains for scaling, clipping,
  depth and unsupported cases. The fight dropped to 57 passes per flip.
* Direct and tilegpu tested direct offscreen RGB565 transfers. Tilegpu
  accounts for packed pairs in 32-bit transfers. Neither activated the
  subimage path on the timed routes. Gcheck repeats tilegpu.
  A trailing nd disables duplicate frames. No frameskip was added.

**Physical regression checks**

The pixels build includes an offscreen comparison executable. Run
`EGL_PLATFORM=surfaceless ./alpha` in an isolated writable session.
The test checks the GLES renderer and compares the lookup and arithmetic
results with integer truth tables. All 393,216 cases passed for six
comparisons across 256 alpha bytes and 256 reference bytes. This covers
byte inputs. Interpolated values close to a rounding boundary can have
different precision on other drivers.

In separate runs, the control and tilegpu (candidate) loaded the original snapshots for
[full-resolution comparisons](../measurements/tekko-psp-pixel-frames.csv).
All 18 overlapping guest counts in combat and seven on the bike had
matching RGBA hashes. The remaining samples were unpaired. All nine
PSP autotest outputs matched the previous checksums, including the
known extra final newline in icache and lsu.

**Single-row transfer diagnosis**

The linear diagnostic logged 60 transfers with a 32-bit transfer unit,
RGB565 target, pitch of 256 RGB565 pixels, and flattened width of 1,024
on a 512×272 attachment. A generic upload check rejected this because the
row exceeded both pitch and target width. In the one-row case pitch is
never used to advance to another row. The original 1:1 raster path clips
the right edge. Row therefore converts just the visible prefix and queues
a subimage against the offscreen color texture in draw order. It does not
move an upload ahead of intervening draws. The code retains the raster
fallback for a live target, multiple rows, other formats, scaling,
multisampling, incompatible dimensions or missing staging memory.

In the first row trial, 83 combat flips produced 1,328 passes, 498 copies
and 1,743 subimage commands. That is 16 passes, six copies and 21 subimages
per flip. This eliminates 47 of the 63 original passes. The change from
57 to 16 passes alone made little difference to speed. Setup and draw
time in the first row trial was 35.4 ms per flip and queued vertex/index
upload time still occupied 42.9 ms per flip. Driver stalls can be charged
to either call site. Further tuning needs to separate GPU backpressure
from CPU copy costs.

To rebuild the final trial, use mode `pixels` with build-ppsspp.sh and
mode `trace` with psp-probes.sh. Store session/pixels as RUN-pixels
alongside RUN-data for psp-pixels.py. Use psp-speed.py --timings-only for
the corresponding speeds. These measurements are short scene samples
with profiling enabled, fixed wall-clock input and no frame skipping.
The earlier trials were exploratory. The pixels patch contains the final
implementation. No changes are enabled in the default build.

**Final physical results**

The row and rowcheck runs used the same ARM binary (SHA-256
`10530a5ffa92c4c2516fc53f0ce6376a02c3521e5e55916e0dac93933ab999c8`).
A clean rebuild differed only in the embedded build time. Each cell
shows the instrumented control followed by the final run and its repeat
where available. Submission gaps include duplicate submissions.

| Scene | Emulation speed (%) | Game flips/s | 95th percentile submission gap (ms) |
| --- | --- | --- | --- |
| Chains of Olympus combat | 13.85 → 14.79 / 14.88 | 8.30 → 8.87 / 8.92 | 131.0 → 119.8 / 118.1 |
| Vice City Stories motorcycle | 47.84 → 49.27 / 48.73 | 14.34 → 14.77 / 14.61 | 60.7 → 61.2 / 63.2 |
| Motorcycle without duplicate frames | 54.49 → 55.53 | 16.33 → 16.64 | 95.5 → 92.8 |

The GTA default pacing tail grew slightly in both samples. The short
runs cannot separate a small regression from normal scene variation.
The shader-only trial was slower in both scenes. No single change
explains GTA's small overall gain. The single-row path never ran there.
Shader classification checks source strings for two-shader programs
with GL names below 4096. These are approximate draw counts.

The final build (narrow in the frame CSV) matched the control at all
21 shared combat counts and six shared motorcycle counts, from 48
captures per scene per build. Both games saved isolated emulator states
after input and resumed in the expected scenes after a full emulator
restart. This checks emulator snapshots only. The final nine standard
test outputs again matched the recorded hashes.

All four [additional graphics captures](../measurements/tekko-psp-effects.csv)
were byte-identical between the rotation control and narrow. Overlap also
matched the PSP reference. Fog differed from that reference on 265 lines,
blend on 20 and blend565 on three. For example, basic fog returned the
initial 44444444 instead of 44ffffff on both builds. This limits what the
test can establish about fog. Investigate framebuffer readback and draw
visibility before using this test as proof of shader correctness.
Run `psp-check-effects.py PSPAUTOTESTS CAPTURE_DIR` with base- and
narrow-prefixed .out captures. It reports reference differences and fails
on a change between builds.

The installed core SHA-256 remained
`5fad612248720eee572634de2eca86f1005763722062b2c03d49d06fa7be5cbc`.
Shared options and the launcher manifest verified. The temporary binaries
and private profile were removed with the launcher active.
