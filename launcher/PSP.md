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
