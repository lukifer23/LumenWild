# Lumenwild • The Lantern Isles

![Title screen at sunset](launcher/screens/title.png) ![The autumn canopy of Copperwood](launcher/screens/wood-air.png) ![A freed Moonwing in the salt mine](launcher/screens/resume.png)

Build a home, mine beneath the islands and restore dawn in this original
voxel sandbox for **Tekko One and desktop**. After victory, your village,
farms and trails stay open. Finish the fourth court for fast travel or
complete six journal deeds to fly over what you built.

[Illustrated first island](launcher/FIRST-ISLAND.md) · [Tekko setup](launcher/TEKKO.md#before-updating) · [Controls](#field-guide) · [Court walkthrough](GUIDE.md#play-an-island) · [Build and test](#local-development) · [Device results](VALIDATION.md#tekko-release-recheck)

## Start playing

On Tekko One, open **Lumenwild**.

| At the title | What it does |
| --- | --- |
| **L1**, then **A** | Learn to Play: 22 short lessons on a safe island |
| **R1** | New island |
| **Start**, then **A** | Carry on with your last island |
| **X** | Combat practice and Lantern Watch |
| **Y** | Sky Trails flying course |

For a first island, choose **Haven** to build in peace or **Expedition**
for the full quest. **Select** opens the Atlas. Pick a place there and
press **X** to be guided to it. **Start** opens the Camp Menu, which has
every other tool. Start and Select together exit to the console's home.

On desktop, install a C compiler, pkg-config and the SDL2 development
files, then run this from the repository root:

```sh
sh src/build.sh desktop
./src/build/lumenwild --play "$PWD/saves"
```

## Things to do

| | Where to read more |
| --- | --- |
| Win three courts, build a star core and restore dawn | [Courts](GUIDE.md#play-an-island) |
| Cross the traps below the mines and beat the Delver | [The Underway](GUIDE.md#the-underway--58) |
| Settle Emberfall or Mirefen and light three beacons for a keeper | [New Shores](GUIDE.md#new-shores--57) |
| Hunt burrowers, spitters and brutes after dark | [Things in the Dark](GUIDE.md#things-in-the-dark--56) |
| Solve mirror vaults and sliding floors | [Prism Vaults](GUIDE.md#find-the-prism-vaults), [Moonwing Hollows](GUIDE.md#moonwing-hollows--53) |
| Lay railways and drive a cart through the mines | [The Lantern Line](GUIDE.md#the-lantern-line--40) |
| Build from 58 plans or draw your own | [Build Lists](GUIDE.md#build-lists--49), [My Plans](GUIDE.md#my-plans--36) |
| Farm, cook, fish and raise grazers | [First supper](GUIDE.md#first-supper), [Tide Log](GUIDE.md#tide-log--37), [Trail Friends](GUIDE.md#trail-friends--38) |
| Run a lodge, write music, race courses | [Lantern Lodge](GUIDE.md#lantern-lodge--47), [Music Room](GUIDE.md#music-room--46), [Bell Run](GUIDE.md#bell-run--48) |
| Sail to three more islands | [Far Shores](GUIDE.md#far-shores--30) |

The [player guide](GUIDE.md) covers all of it.

## New in 5.9

* **Mining:** brushing a neighboring block keeps half your progress. It
  used to start again from nothing.
* **Sound:** footsteps can be heard over the music, and every material is
  about as loud as the next. Busy moments no longer cut other sounds short.
  The Underway and the Delver have their own music.
* **Menus:** the Camp Menu lists its shortcuts as buttons, and every
  setting explains itself. **Detail** is now **Picture**, Fast or Sharp.

![The Camp Menu and Settings in 5.9](measurements/menus-5.9.png)

* **Guide:** this page is short, and the details moved to the
  [player guide](GUIDE.md).

Saves, islands and co-op are the same as in 5.8.

## Local development

See [the development record](VALIDATION.md) for verified builds and remaining hardware checks. From the project root, run `sh src/test.sh` for the host suite. On a multicore desktop `LW_TEST_JOBS=4 sh src/test.sh` compiles up to four test executables at once and keeps playback in order. Run `./src/build/lumenwild --play "$PWD/saves"` for a separate local profile. The original HOME release folder is outside Git. Use the same revision on every peer.

* For the existing three-game launcher, `bash launcher/package.sh`
  builds `src/build/Lumenwild-5.9-Tekko.zip` with the local toolchain
  and private SDK. Use the [update guide](launcher/TEKKO.md) in that ZIP.
  Set `TEKKO_SDK` to the absolute directory containing the ARM hard-float
  `libSDL2.so` and `libz.so`. Set `SDL_HEADERS` to the SDL 2.32.10 include
  directory if it is outside `src/build/SDL2-2.32.10/include`.
  The launcher uses the sibling `../Barellwing` checkout (override with
  `BW_ROOT`) and its local tools, including Zig 0.14.1. The build reads
  the launcher, icon and fonts from commit `378e415` without changing
  that checkout. A source export of that revision also works with the
  same toolchain. See the [5.4 build record](VALIDATION.md#controls-54)
  for current checks and the [5.3 device run](VALIDATION.md#tekko-release-recheck)
  for the previous handheld baseline.
* The standalone `sh src/build.sh tekko` target builds
  `src/build/HOME/lumenwild`. Both configurations use the same save
  directory on the console. Back it up before first play.

The updated verifier also writes `route.csv` with presentation intervals, CPU paint times, peak process RSS and world generation time. It samples eight scenes at two distances, including underwater and shoulder views. A verification run never opens the game saves. Allow the full route to finish before launching another run.

To check the railways separately, run the following from the repository
root after building. This uses no save directory, controller or display.
The default compares 128 islands and runs two carts for 230,400 ticks.
Pass `--sweep` to compare 16,384 islands.

```sh
cc -std=c11 -O2 -DHEADLESS src/railsoak.c -lm -o src/build/railsoak
./src/build/railsoak
```

For a repeatable offscreen comparison, run `./src/build/renderwalk`
after the host suite. It checks the color and depth of each frame on
40 camera paths with one and two render threads. Use
`./src/build/renderwalk --time > walk.csv` to time only the two-thread
pass. The measurements cover drawing and the HUD, excluding display
sync, simulation, sound and disk writes. The test builds its islands
in memory and never opens a player profile.

## First run on a Mac

Unzip and open Terminal in the extracted Lumenwild folder. The ARM Linux target is for Tekko. Build locally on macOS with the Command Line Tools and SDL2 development files. Check for existing tools first. If needed, install Apple's command line tools with `xcode-select --install` and the missing packages with `brew install sdl2 pkgconf`.

```sh
cd src
sh build.sh desktop
./build/lumenwild --play "$HOME/Lumenwild-local"
```

For the Mac server and cable helper alone, run `sh build.sh host` in src. This path uses the system C compiler and requires no SDL. All builds stay in src/build by default. Apple Silicon host tools were cross-compiled during development. Actual macOS runtime testing is still due.

## Try a standalone build on one Tekko

For the 5.9 ZIP and the existing three-game launcher, follow the
[Tekko update guide](launcher/TEKKO.md). The instructions below cover
the separate standalone folder created by `sh src/build.sh tekko`.

1. Save and exit any other game. Confirm the home screen is idle and the correct development unit is attached. Keep any existing MTP and serial sessions exclusive. Stop if another session is using the port. Check the OS, available space under /home/player and /tmp, and that /usr/local/bin/appctl and SDL2 are available. The 128 GB retail label tells us nothing about free space. Allow at least 10 MiB temporary space for each capture run and 64 MiB for saves and backups.
2. Use your existing MTP client to copy the built src/build/HOME/lumenwild directory into HOME. The result should be /home/player/lumenwild/lumenwild. Use a fresh directory. If it exists, preserve it and verify the backup before updating. Do not copy the source tree or write to Barrelwing's directories. Close the MTP transfer.
3. Use your normal authorized USB serial shell. Verify the path, checksums and permissions. These commands run on the console.

```sh
cd /home/player/lumenwild
sha256sum -c SHA256SUMS
chmod 755 lumenwild tether
sh launch.sh verify
```

Run each command only if the last one succeeded. The wrapper verifies the manifest again and looks for an idle launcher using the 0.1.0 supervisor. It uses the existing appctl permission path. If it refuses, inspect its status before continuing. The command queues a launch. Wait for the home screen to return. The printed directory under /tmp contains detail0.txt, detail1.txt and 21 BMPs. Inspect /dev/shm/application/application.log if available. A second run with `sh launch.sh single` compares one rendering thread. Each run uses a new output directory. Neither diagnostic opens the game saves.

4. At idle home, run `sh launch.sh play` from the same directory. Choose Local World → slot 1 → Expedition → Play. Toggle Show FPS under Settings. Start at low detail with a 36-block view. Try 24 if slow. Select Save and Leave, then Exit at the title. Relaunch and verify changes.
5. The application uses /home/player/.local/lumenwild for saves. Check that its parent is writable by player. Back up the folder when the game is closed. Each of 90 slots uses isleN.lw, a .new file during writes and a .bak fallback. Current builds also use an advisory .lock file per slot. Leave it in place. An occupied slot resumes its original seed and mode. To reclaim a slot, close the game and archive all of that slot's files together off-device first. Do not mix builds or open a save twice. Remove only the newly copied game directory after exit to uninstall. Keep saves for later. Nothing registers the app permanently.

## Field guide

| Action | Controller | Desktop |
| --- | --- | --- |
| Learn to Play from title | L1, A | Left bracket, Enter |
| Camp Tools | Start → R2 | Escape → T |
| Test buttons from Settings | Y → Y, then Y to finish | Q → Q, then Q to finish |
| Walk, look | Left and right sticks | WASD, mouse or arrows |
| Jump, swim up, glide | A | Space |
| Guard ledges, dive, fly or climb down | Hold B | Left Ctrl |
| Sprint | Hold Select+L1, keep L1 down | Left Shift |
| Attack, shear or mine | Hold R2 or D-pad right | Hold left mouse or T |
| Place, use, harvest, open a vault | L2 or D-pad left | Right mouse or R |
| Browse grazers, track one | Select → L2, then X | M → R, then E |
| Care for a grazer, rename a friend | Y, then X | Q, then E |
| Claim a find at the gold marker | Tap L2 on the grazer | Right mouse or R |
| Lantern Watch, from title | X, then Y before attacking | E, then Q |
| Court, kit, begin | Left / Right, L1 / R1, A | Left / Right, [ or ], Enter |
| Skip Watch countdown, brace | Up, B | Tab, Left Ctrl |
| Turn toward lamp or wisp | L1 or R1 | Left or right bracket |
| Mend lamp, eat | X beside lamp, Y | E beside lamp, Q |
| Maps after run, switch difficulty | Y, then Y if unlocked | Q, then Q if unlocked |
| Tide Log | Start → R2 → Tide Log → A | Escape, then M |
| Trail Posts, choose a plan | Start → L2, then Y | Escape → R, then Q |
| Add or edit a sign, write a name | Y on a post, then X | Q, then E |
| Apply name, save sign | Start, A | Enter, Enter |
| Zoom in the post list, clear in editor | Select+R1 | G |
| Track a post, view it on Atlas | A, X from post list | Enter, E |
| Cove Log | Start → R2 → Tide Log → A → Select+R1 | Escape → M → G |
| Call or ask a hatchling to wait | Y | Q |
| Chart or portrait in Cove Log | X | E |
| Track selected turtle | A | Space |
| Change cove | L1 or R1 | [ or ] |
| Wave Dash after a family reunion | Tap Select+L1 in water | Tap Left Shift in water |
| Cast or reel with seeds selected | Tap L2 | Right mouse or R |
| Open an aquarium, display or retrieve | Y, then A or X | Q, then Enter or E |
| Cook at an idle glazed oven | Y | Q |
| Share an active meal in conversation | R1 | Right bracket |
| Belt | L1 and R1 | Wheel or 1–8 |
| Tool Belts | X → R2 on Pack | E → T |
| Edit or copy a belt | Y or X on shelf | Q or E |
| Default slot, save, remove from shelf | Select, Start, Select+R1 | M, Tab, G |
| Stick tuning in Settings | Y → X | Q → E |
| Pack, workbench | X, D-pad down | E, C |
| Charms | X → X → R1 | E → E → ] |
| Gear, outfits | X → X, then Y | E → E, then Q |
| Change tabs | Left or right in pack | Left or right |
| Filter current inventory tab | Select | M |
| Belt slot in pack, store / take one in vault | L1 / R1 | [ / ] |
| Edit a music box, open song tools | Y, then Y | Q, then Q |
| Add a note, listen, save the grid | A, X, Start | Enter, E, Tab |
| Talk to a resident or eat a snack | Y | Q |
| Track a request, see tips in a conversation | X, Y | E, Q |
| Show the recipe in Tips, return to the offer | A, B | Enter, Escape |
| Accept the selected offer in the trade list | A | Enter |
| Trail lights in the surface Atlas | Select → R2 | M → T |
| Prism Vaults from Glowdeep on the Atlas | Y → R2 | Q → T |
| Turn a prism, collect a cache | L2 | R or right-click |
| Atlas and journal | Select then right | M then right |
| Match a block in solo play | Select+R1 | Middle mouse |
| Crew rally | Select+R1 | P or middle mouse |
| Open plans | Start, then L1 | Escape, then left bracket |
| Plan Index, browse a set, preview | Start in plans, Left/Right, A | Tab in plans, Left/Right, Enter |
| Build list on a plan or saved drawing | Select+L1 | F |
| List copies, material on flexible plans | L1 / R1, L2 / R2 | [ / ], R / T |
| Include vault, pin list, resume | X, Y, Start | E, Q, Tab |
| Reopen pinned list | Down → Select+L1 | C → F |
| Review, confirm, equip, place | A, A, A, L2 | Enter three times, R |
| Browse topics in Field Guide | X | E |
| Previous or next plan set | L2 / R2 in plans | R / T |
| Rotate, find supplies | X, Y in plans | E, Q |
| Toggle unlocked flight | D-pad up | F |
| Pause or save | Start | Escape |
| Open Outings | Start → D-pad Right | Escape → Right |
| Track, use shortcut, check rewards | A, X, Y in Outings | Enter, E, Q |
| Crew and saves | Start → R1 | Escape, then right bracket |
| Switch view | Start → X | V |
| Respawn after defeat | A | Space or Enter |
| Practice at the title | X | E |
| Start Sunbrace practice from the title | X → X → A | E → E → Enter |
| Face a wisp in Sunbrace practice | Tap A | Tap Enter |
| Catch a wisp attack with a Sunbrace | Tap B | Tap left Ctrl |
| Sky Trails at the title | Y | Q |
| Recent island preview at the title | Start | Tab |
| Find a new island at the title | R1 | Right bracket |
| Test pad in Settings | Y | Q |
| Navigate, accept, back | D-pad or stick, A, B | Arrows, Enter, Escape |

SDL button names may differ from printed labels. Avoid Start and Select together due to system shortcuts. Walking automatically steps up one block. Recall in the pause menu takes you to camp and costs food. Your chosen cot remains your respawn point.

* **Expedition** has hunger, falls, drowning, night wisps and an open-ended beacon quest. A death keeps the pack and costs score. Lanterns deter attacks nearby. Keep berries for snacks or craft seeds from them. Hold dig on roaming wool creatures for fleece.
* **Haven** keeps gathering and crafting while disabling danger and hunger. **Creative** starts in flight with unlimited stock. **Dusk Rush** ends at the third day rollover if the beacon is still dark. A lost slot remains as a result. Press X on the result screen to prepare a same-seed attempt in an empty slot.
* Complete any three of the four courts and use each gold cube. Creative and legacy altars start open. Three copper and four planks make a drill. Mine three cyan sunstones below height 13 and save three more copper to make a star core. The player with the core uses the purple hearth at the center of camp, X64 Z64. Restoring dawn ends hostile encounters and keeps the world playable.
* Pin items from the pack to the active slot. Gear works automatically. Plant seeds on top of earth or meadow. Use ripe crops to harvest three fruit and recover one seed. A full stack leaves the crop unpicked. Craft glass for windows that let you see out while keeping a solid wall. Use a cot to set a respawn point. Stand within a few blocks of a vault and open the third inventory tab to store a stack or withdraw one if your stack is empty. Vault contents are shared across all vaults. Creative skips storage.
* The journal tracks six crew goals. Three unlock gliding by holding jump while falling. Six unlock flight for everyone. Rally markers last 30 seconds. Teal map dots show teammates. A pink square marks camp. The magenta marker is the last rally call.

## Multiplayer

Only play on trusted, isolated connections. There is no encryption, account system or authentication. Anyone who reaches a listening game can claim an unused slot and change that world. Never port-forward the service. All participants need the same build. The host owns the world, inventories and simulation. Join with the same guest number each session. Online menus do not pause the world.

**Direct IPv4** works wherever compatible hosts already have IP connectivity. Choose Host Co-op on one device, then Join a World on the others. Set guest 1, 2 or 3, enter the host's reachable IPv4 address one byte at a time and select Join Address. X advances a byte by ten. Uses TCP 36470. The graphical host can also play, for up to four players total. A headless server supports three guests. Do not assume that stock USB gives a network address.

**Two consoles and one Linux PC or Mac** is experimental. Connect each
handheld's OTG port to that computer with its own USB-A to USB-C data
cable. A data hub can supply extra ports. It still needs the computer.
This setup saves the shared world on the computer. Use guest 1 for one
player and guest 2 for the other. Use distinct serial devices, with
only one program accessing each port. One physical Tekko and a simulated
second connection have been tested. Two physical units are still pending.

1. In src on the computer run `sh build.sh host` then `./build/islesd --server "$HOME/Lumenwild-crew" 1701 0`. The default bind is loopback only. Modes 0–3 follow the menu order. Existing saves take priority over seed and mode. You can instead use Host Co-op on a desktop game on a trusted network.
2. From src in one new terminal per device, list `ls /dev/cu.usbmodem*` on macOS or `ls /dev/ttyACM*` on Linux. Identify the exact console by attaching one at a time. Run `./build/tether /dev/cu.usbmodemEXACT` with its actual path. The initial phase is a manual serial terminal. Press Return if needed. Use an existing authorized session or sign in if prompted. The helper sends no login commands and stores no credentials.
3. From the handheld shell launch the game as above. After it reaches the title, run `sh /home/player/lumenwild-v2/usb-session.sh` in the same serial terminal for the three-game setup. The standalone `/home/player/lumenwild/tether` requires working loopback. Keep it in the foreground. Wait for LWREADY. On that handheld choose Join a World, select a unique guest slot and choose USB via PC or Mac. Repeat for other devices. A local TCP connection to 127.0.0.1 port 36471 now travels over the serial helper to the computer's loopback server. No new network service is installed.
4. Leave from each game's menu. Ctrl-] in the computer terminal ends a stuck link. The helper handles one session. Reopen a normal terminal and sign out of any remaining serial shell after use. Stop the dedicated server with Ctrl-C so it saves. If a link fails, check its slot, server, serial ownership, shell output on the same channel, loopback availability and cable. A true UART at 115200 may be too slow. USB CDC performance must be tested.

**One bare OTG cable between handhelds remains unverified.** The 0.1.0 gadget exposes serial and MTP. Two devices in peripheral mode cannot host one another. This release does not force USB roles, change power delivery, upgrade firmware or install drivers. Validate a supported host role, device enumeration and a usable transport on a separate test setup before attempting a direct link. See RESEARCH.md for the decision and test sequence.
