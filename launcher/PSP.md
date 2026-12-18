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
