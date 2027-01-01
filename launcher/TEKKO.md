# Lumenwild 6.4 for Tekko One

This local update targets the existing three-game installation on the
GA36-MB A23 Panel 2. The recorded unit reported goodluckOS 0.0.1 and
had the 0.1.0 supervisor. It already supplied ARM hard-float SDL2.
The ZIP contains the game folder, both guides and screenshots. It does not include
a system image, saves or an SDK.

## Start here

Press **L1** for Learn to Play, then **A** at the
title for a guided Haven in an empty slot. See the [first lessons](FIRST-ISLAND.md#learn-to-play).

**SEL** means **Select**. Tap and release Select for the atlas. A **+**
means hold Select first and press the other button while holding it.
An arrow means release the first button before pressing the next.
For example, **Select → Select+L1** means open the atlas, then hold
Select and press L1 for Far Shores. No stick clicks are required.

**Camp Tools** opens with **Start → R2** while exploring on foot.
Release Start first. The [system shortcut](https://github.com/CodeZombie/goodluckOS/blob/0.1.0/README.md#controls)
for Start and Select together exits the game. Use Up or Down to choose a
tool, A to open it and B to go back. In solo play the first row is the
Field Lens. Builder and Field Lens are unavailable in co-op.

**Check the buttons** from Settings. Press **Y** for Controller and **Y**
again for the test. Press each button separately and check Last Press.
Press **Y** to finish testing, then **B** to return to Settings.

* **Already installed?** Open Lumenwild and look for **6.4** on the
  title screen. Press **Start → A** to resume. Press
  **R1** for an empty slot. The [illustrated first island](FIRST-ISLAND.md)
  covers your first outing, saving and the ferry.
* **Updating?** Read [Before updating](#before-updating) first. Only
  `lumenwild-v2` contains game files. Keep both Markdown guides and the
  `screens` folder together on your computer for offline use.
* **Checking performance?** Start with standard detail. In the 5.3 GA36-MB test,
  standard detail took 18 ms per frame at the median and high detail
  took 32 ms. Use **Settings → Y** to check buttons, sticks and sound.

**Keep lesson progress** by backing up the entire profile. Each island
has its own lesson bookmark. Save and Leave before switching versions.
The 5.4 controls still need a physical button check on the handheld.

## Game Library

Press **X** from home or press **A** on
**Game Library**. The three featured games keep their own rows.
Use **Up/Down** to browse, **Left/Right** to filter by system, **A** to
play, **X** to rescan the current filter and **B** to return home.

The menu scans files directly inside the gba, gb, gbc, snes, psp
and psx folders under `/home/player/roms`. It uses the installed
RetroArch cores and the player's settings. For PSP, check that
the configured system directory contains the matching PPSSPP
support files. The update archive excludes ROMs and emulator assets.

Keep `library.cfg` beside `home`. Library launches synchronize video
to the display and use three buffers on the GA36-MB. This keeps the
emulator from requesting a fourth full-screen buffer. RetroArch
reads the settings for that session only. Existing
game saves retain their normal paths. The three featured games keep
their existing launch commands.

For a host regression check, set `TEKKO_TEST_ROMS` to an absolute
path to the ROM tree and `TEKKO_EXPECT_GAMES` to the expected
visible count before running `bash launcher/build.sh`. This checks
navigation, drawing, filtering and command construction without
running emulators. On the handheld, run `home --verify` through the
supervisor while idle and check the detected count in the application log.

### Native Doom

From Barrelwing, press **Down** three times and **A** on **DOOM**.
Use **Up/Down** to choose Doom, Freedoom Phase 1, Freedoom Phase 2 or
FreeDM. **A** launches the selection and **B** returns to the DOOM tile.
The menu skips unavailable games. The same games and save profiles
remain accessible from **Game Library → Native**.

The home menu runs
the console's own `/usr/bin/chocolate-doom` directly. The 5.4 update
contains only launcher support. It requires the existing engine and
an IWAD, the PC game data file.

The bundled `/usr/share/games/doom/doom1.wad` provides the nine maps
of the shareware episode. For the full campaign, copy your own PC
`DOOM.WAD` into `HOME/roms/doom/` and press **X** in the library.
The scanner recognizes `doom.wad`, `doomu.wad` and `doom1.wad` in
any letter case. It prefers the four-episode Ultimate edition over
the three-episode registered edition, then shareware. Only one row
appears. The native filter disappears when no native game is available.

For two independent campaigns without commercial data, extract
`freedoom1.wad`, `freedoom2.wad` and `COPYING.txt` from the
[Freedoom 0.13.0 release](https://github.com/freedoom/freedoom/releases/tag/v0.13.0)
into `HOME/roms/doom/`. Phase 1 has 36 maps and Phase 2 has 32.
Each gets one Native entry and its own save directory. Both are
optional and work independently of the original Doom entry.
The launcher checks the archive directory, Freedoom marker and map
names. These checks cannot detect every form of damage.

**FreeDM** uses the separate `freedm.wad` from the same upstream release.
Place it in `HOME/roms/doom/` with its license and credits. It contains
32 deathmatch arenas. Launching it alone lets you explore the maps.
A competitive match needs another player and a network session.

The controller profile uses the left stick to move and strafe, the
right stick to turn, **R2** to fire or confirm, **A** to use or go back,
**X** to run, **L1/R1** to cycle weapons, **Start** for the menu and
**Select** for the map. Use the left stick to navigate menus.
Press **R2** twice on an empty save slot to accept its map name. Back up
`HOME/.local/tekko-doom/` to keep the separate profiles for shareware,
registered, Ultimate, both Freedoom phases and FreeDM. The original Chocolate Doom profile stays intact.

## Before updating

1. Save and leave the current game. Exit to the launcher. Use the normal
   data cable and confirm that the connected device is your Tekko.
2. Back up **both** `/home/player/lumenwild-v2` and
   `/home/player/.local/lumenwild` to a separate location and verify
   the copies. The second folder holds all players' saves and settings.
   Keep any existing `pre-1.7` or other rollback folders.
3. Extract the ZIP on the computer. Copy the **contents** of
   `lumenwild-v2` into the existing `HOME/lumenwild-v2` game folder
   using the normal MTP transfer. Keep other files in the destination.
   Leave the live launcher, OS, ROMs and profile directory alone. Close
   the transfer before starting the game.
4. In the console's usual authorized serial shell, verify the transferred
   files and restore executable permissions if needed.

```sh
cd /home/player/lumenwild-v2
sha256sum -c SHA256SUMS && chmod 755 lumenwild tether home playtest
```

All eight entries must pass. If one fails, repeat the transfer or restore
the backed-up game files before launching. Run `sh launch.sh verify` at
the idle launcher to check rendering without opening saves. Wait for the
launcher to return. The resulting temporary folder contains captures
and `route.csv`. Compare the village and storm rows at ranges 36 and 24.
The p95 interval includes display sync. The p95 paint time measures
just the drawing work. The default matches the panel refresh rate.

## Moonwing Hollows

A Moonwing waits in the mine under each Far Shore. Bring its
three stars to life and it will scout for ore on the way home. The
first floor takes two slides at par. The last takes eleven.

1. Press **R1 at the title** for an empty slot with Far Shores selected.
   Choose Haven for a quiet first visit. In World Select you can also
   press **X**, choose any 256 × 256 layout and press **X** to apply.
2. At camp press **Select**, then **Select+L1** for Far Shores. Choose East,
   Far or South with Left and Right. Move down to Salt Mine. Press
   **Y** to switch to Moonwing Hollow and **X** to take the ferry.
   **A** tracks the route on foot.
3. Follow the road past the lighthouse and down the ramp. Use **R2** to
   cut a three-block-high doorway in each of the two salt walls. Aim at
   the sun lens on the pedestal and tap **L2**. Walk around the pedestal
   and down the lit steps behind it. The center door leads to the first
   floor. The other two lead to the longer puzzles.
4. Inside, press **Y** for the floor map. Up points away from the
   doorway. Aim with the pad or left stick. The dotted line and
   brackets show the stop. Press **A** to send the golden stone all the
   way to the edge or the next slate block. Cross the pink flowers in
   either order, then **stop on the star**. Passing over it keeps the
   stone moving. Outside the map, aim at this room's tiles and tap
   **L2** to slide in the direction you're facing.
5. **Y** on the map finds a shortest next move from where you are now.
   **X** takes back the last slide. **Start**, then **A**, restarts
   the floor. **B** cancels a restart or returns to the mine. After
   a clear, **X** guides you to the next dark star or back to the
   ferry. At the lighthouse press **Select**, **Select+L1**, **X** for home.

Match par for gold. One or two extra slides earn silver. Longer
runs earn bronze. All three count. Each floor awards 100
score once. Your best stays on the island across retries.

The first freed Moonwing hovers beside exposed copper underground.
The second finds sunstone too. You still need a drill for sunstone.
Look below Y15, within eight blocks, with open air in front of the ore.
Glass and solid rock block the scout's view. **R2 on the surface
atlas** toggles the guide lights and scout. Free all three to cut the
time for stone, basalt, copper and sunstone roughly in half outside
Creative. You still collect one drop per block.

### Bring a saved island

In World Select, highlight your slot. Press **X** to copy and choose
an empty destination. On an older 256 × 256 island tap **L2** to turn
**Add Hollows** on. For a compact island press **X** and choose a
wide layout. **A** makes the copy. An existing salt lens stays collected.
The game checks all three proposed sites. An edit or an occupant in
the way cancels the copy and leaves the destination available.
An existing wide world keeps its current mines until you opt in.

The floor map pauses solo play between moves. A hosted island keeps
running. Players in the same room share the stone, best runs and
colony rewards. When two players try the same turn, the host accepts
one move. Use the same release on both devices.

## Lantern Watch

Press **X** at the title, then **Y** before your first attack. Keep the
courtyard lamp burning through three waves. You have two minutes,
including building time. Your island, pack and save slots stay separate.

1. Pick **Apple Green** with Left or Right. Choose **Gale Bell** with
   **L1 / R1**, then press **A**. All four kits are free to try.
2. Look down and place a short wall with **L2**. Leave a path to the
   lamp so you can get to both sides. **R2** recovers a plank. Wisps
   can break your cover. The outer doors and lamp need clear space.
3. The first Ember comes from the north. Watch for the orange cross on
   the map and the light above the entrance. **Up** skips the countdown.
   Violet wisps chase you. **R1** turns you toward a wisp and **L1**
   faces the lamp. The right stick takes over immediately.
4. Hold **R2** on an Ember to draw it away from the lamp. The Bell can
   catch several wisps in one arc. Turn toward a charging wisp and tap
   **B** on the flash. **Y** eats a snack. **A** jumps.
5. Each wisp drops two Sunstone. Stand close to a damaged lamp and
   press **X** to spend four Sunstone and restore up to two lights.
   You get four more planks and a berry between waves. Press **Start**
   to pause and review the controls.

Finish with at least four lights for silver. Keep the lamp untouched
for gold. A repair can save your run, but the lamp still remembers
each hit. After a clear, choose **Y** for maps and **Y** again to try
**Eclipse** on that court. Expect 12 wisps, a double arrival and two
lights lost per lamp hit. You start with six planks and one snack.

Each of the four courts keeps separate records by kit and difficulty.
A higher medal wins. Ties favor more light, less damage, a faster finish
and then more health. Keep both `watch-a.lwc` and `watch-b.lwc` with
your profile. The game can fall back to the previous verified records
if a write is interrupted. A profile warning means your result may
only last for the session. Leave and return to the selector to check.

## Turtle Cove

For a first rescue, choose **Haven**. Walk south from camp to the end
of Sunfin Pier. Look left for Nori, the large turtle with the gold
cross on her shell. Aim at her and press **Y** to open the Cove Log.
You can also open it anywhere with **Start → R2 → Tide Log → A → Select+R1**.

1. Highlight Pippa, Kelp or Bubble with **Up/Down**. Press **X** to
   switch between the portrait and the depth chart. Pink shows your
   position in the cove, gold marks your selection and darker water
   means a deeper pool. **A** tracks the selected turtle.
2. Follow the compass to the colored bubbles. Hold **B** to dive and
   **A** to rise. Aim for the matching shell. When the brackets and
   **Y Call** appear, press **Y** once.
3. Swim back toward Nori. Leave the center of the nest open so the
   hatchling can swim in. If the compass asks you to slow down, wait
   for the little one. If the path is closed, move aside or mine an
   opening into the water. A hatchling fits through a single water
   block. Glass stops it.
4. The chime and the Home count confirm the rescue. If you were
   tracking that hatchling, the compass switches to the next lost
   sibling. To stop partway, face your companion and press **Y** or
   choose **Y Wait** in the log. It finishes its stroke and waits
   there. You can save during a rescue and keep swimming after reload.

Reunite a family to unlock **Wave Dash** for the crew. Press **Select+L1**
in water and steer with the left stick. Watch the turquoise recharge
line above the belt. **X → X → Y** opens Outfits. Choose **Shellback**
and press **A** for the diving mask, snorkel and shell pack. Each
complete family adds a badge. The dash works in any outfit.

Look for the twin bubble trails below a complete nest. **Nest Air**
means you can breathe here. The effect reaches 3½ blocks through clear
water. In Expedition, watch the air meter outside that pocket.

With Far Shores, use **L1/R1** in the Cove Log to browse three other
families. Each additional complete family shortens the recharge by
eight simulation ticks, down to about 1.7 seconds for all four. On
older islands without a lagoon, open **World Select → X → Select**
and add Lagoon to a copy in New Trails.

Each player can guide one hatchling. Choose different siblings and
leave space for one another at the nest. A friend can take over after
you disconnect. Use the same guest seat to continue your own rescue.
A shared world copy keeps the escorts with their players.

## Build Lists

**Build your first racetrack on Haven.** Start with **Start → L1**.
Press **Start** again for the Plan Index. From Basics, press Left
for Bell Run and go down three rows to Bell Yard. **A** shows the
finished shape. **Select+L1** opens its build list from either view.

1. You need 15 planks, a lantern and three cut stone. Haven gives
   you the wood and lantern. Press **A** to see the shortfall. One
   batch turns three ordinary stone into four cut stone.
2. Press **Y** to pin this list and **Start** to resume. Aim at a
   stone you can mine. Gold brackets and a counter show what it adds.
   Hold **R2** to gather. Listen for the chime after the third stone.
3. Press **Down → Select+L1**. **A** opens the review. Read the ingredients
   under **Use**, the batch output under **Make** and what will remain
   in the Pack under **End**. **B** cancels. **A** confirms the order.
4. **A** equips the plan. Stand a few steps back from level ground
   with a clear 3 × 5 patch. Press **L2** to build. You'll have one
   extra cut stone for the next project. Aim at the cyan clock and
   press **L2**, step onto it, touch all three gold tiles and return.
   **Y** at the clock shows the best lap.

### Plan a bigger job

The index checks one copy against your Pack. **Ready** means you
already have the pieces. **Craft** means you can make them. **Gather**
means some ingredients are missing. Preview a locked plan to see its
unlock hint. In Creative all materials are free.

- **L1/R1** sets one to nine copies. **L2/R2** changes material on
  flexible plans, including blocks you haven't collected yet.
- **Up/Down** inspects each part. A gold edge marks finished pieces
  and blue marks ingredients. Pink amounts are still missing. **A**
  cycles through shortages. For glass, brick and mosaic, **Left/Right**
  switches between hand and oven recipes. Oven batches need an idle
  oven nearby. The mosaic oven recipe needs village trust 3.
- **X** lets the list draw on the shared vault. Check **Take** to see
  exactly what will leave it. Stand near a vault to withdraw. A change
  in the order before confirmation means you must review it again.
- **Y** pins one list in place of a pinned recipe. Gathering and
  preparing supplies leave them in your ordinary Pack. Each **L2**
  placement spends only the parts for that build.
- For a personal design, press **Select+R1** in Build Plans, select a saved
  drawing, turn or mirror it, then press **Select+L1**. Renaming the drawing
  keeps the pin. Replacing its geometry clears the old pin.

**X in the Field Guide** opens the index. Use Left/Right to change
tabs, Up/Down to choose a topic and A to read it. B returns to the
page you left. The Build tab covers plans, supplies, railways, light
and music.

## Bell Run

**Try a first lap in Creative.** Press **Up** to land. Stand a few
steps back from a flat 3 × 5 site. Leave room above it and keep other
courses more than ten blocks away.

1. Press **Start → L1**. From Single, press **L2** once to reach Bell
   Run. Move **Down** three times to Bell Yard. Choose **A**, look at
   the grass where the near edge should go and build with **L2**.
2. Aim at the cyan clock near your feet. **Y** opens its map. The top
   of the map is north. The white dot is you. Use the D-pad to check
   each bell's position and height relative to the clock. **Y** shows
   the rules, **X** shows the island times, and **B** goes back.
3. On foot, use **L2** at the clock and stand on it. Take as long as
   you need to look around within the two-minute ready period. Step
   off to start. Touch every gold bell tile in any order. A chime,
   sparks and the counter confirm each one. Return to the same clock
   within two minutes. **L2** at a clock ends a live attempt.
4. Aim at the clock and press **Y → A** to trace the fastest order.
   The dotted line joins visits, including the return to the clock.
   Use the D-pad to check the height at each stop.

**Kite Jump** adds a three-block climb. Aim for the red mat, then use
**A** to leap. Steer onto the upper deck with the left stick. If you
drop back onto a mat, it bounces you. Hold **B** for a soft stop.
Fleece also cushions falls. **Sky Crown** has two jumps. Start at
the bell on your left, climb to the far corner, cross the middle
deck and take the second mat up to the long side. Return to the
clock from above.

Each island has three ribbons. Finish a lap, finish one with four or
more bells and finish one with a height difference of at least two
blocks across the clock and bells. You can earn all three in one run.
Open **X → X → Y** and press **Up** from the first outfit to try
Skyrunner. Turn with **L1 / R1** and wear it with **A**.

### Build your own course

| Plan | Space | Materials |
|---|---|---|
| Run Clock | 1 tile | 1 plank and 1 lantern |
| Bell Tile | 1 tile | 1 plank and 1 cut stone |
| Spring Mat | 1 tile | 1 plank and 1 fleece |
| Bell Yard | 3 × 5 | 15 planks, 3 cut stone and 1 lantern |
| Kite Jump | 3 × 5 | 24 planks, 4 cut stone, 1 lantern and 1 fleece |
| Sky Crown | 5 × 5 | 53 planks, 5 cut stone, 1 lantern and 2 fleece |
| Tidal Deck | 1 tile | 1 plank |

Use two to eight bells within ten tiles of the clock on each horizontal
axis, up to ten blocks higher or six lower. Leave two clear spaces above
each landing and more above a mat. The first sixteen mats get map markers.
**B + L2** places against a clock. **R2** recovers the parts when your
pack has room. **Select+R1** picks a matching plan in build mode. You can copy
a whole starter course using My Plans.

A clock keeps a separate best for each arrangement of bells and mats.
Changing one of those pieces ends the current attempt. Rebuilding a
previous arrangement restores its best if it is still among the twelve
layouts kept on the island. Changing scenery or deck finishes leaves
the record in place. Ties keep the earlier order. In a crew, each runner
has an individual timer and shares the island's fastest time and ribbons.
The host keeps ticking while a guest reads the chart.

## Lantern Lodge

**A garden for Cress** takes one room and a little space beside it.

1. From camp, follow the road to either village. Finish three requests
   in the same village to earn the **Lodge** plan. In Creative you can
   build it immediately. Bring 19 planks, two lanterns, a cot and a vault.
2. Press **Start → L1**. From Single, tap **R2** twice and **Down** twice.
   Press **A** and build with **L2** on flat ground. Walk in. Aim at
   the cot and press **Y**. Use the D-pad to choose **Cress** and **A**
   to invite her. **L2** at the cot still sets your return point.
3. Give Cress **3 Earth** for **4 Seeds**. Build a **Nursery** just
   outside using those seeds, **4 Earth** and **4 Cut Stone**. Starting
   on the Lodge row, tap **R2** twice to find the Nursery. Keep all
   four plants within five blocks of her desk on both map axes.
   Talk to Cress again. The garden stays where you put it.
4. Bring a **Trail Pie** and a **Sunfruit** for her brother. **R1**
   on the receipt previews the **Herb Range** plan. Build it for
   watered crops and two ovens.

**Y** at the animal, cot or desk opens the next wish. Use **Y** again
for a hint and **A** to hand it in. Aim below the guest and use **L2**
to open the vault or read the shelf. **Select → Right → Right → Y**
opens the register anywhere. Choose a guest, then **A** for the Atlas
or **X** to follow the route. Return to the room to deliver a gift.

| Guest | Build near their desk | Earn after three wishes |
| --- | --- | --- |
| Rill, river otter | 3 glass blocks and 2 Cut Stone | Tide Well for fishing and two fish displays |
| Noll, bell bat | A Music Box and 3 lanterns | Sun Organ with a beam switch for the music |
| Brio, tailor finch | 2 Fleece and a bookshelf | Songbird Nest with space for another guest |
| Cress, garden toad | 4 watered Sunfruit plants | Herb Range for harvesting and baking |

For a custom room, set a vault or bookshelf one to three steps from
a cot on the same floor. Leave a clear walk between them, with at
most one corner. Give the furniture and walk two clear blocks above,
a roof three to five blocks up and a lantern beside the walk or in its
roof. **Y** at the cot shows what is missing. Each guest needs their
own cot and desk. For building wishes, use the area from two blocks
below the desk to four above. Finished wishes and plans stay with the
island even when the guest leaves.

Press **X → Start** in a conversation to free the room. Removing a
required part can also send the guest home. Finish all four stories to
earn the **Innkeeper** outfit in **X → X → Y**. Each friend still
has three rotating trades. In Creative, pack requests are free and
building requests check the actual room and garden.

## Music Room

Try Haven near Pip. Stand beside the hearth and point at an open
patch of mosaic. Press **Start → L1** for Build Plans. From Single,
tap **R2 twice** and move **Up** from Garden. Choose Music Box
with **A** and place it with **L2**. It takes one plank.

* **Y** at the box opens its song. In the grid press **Y** for
  Tools. Move down three rows to Starter Song. Choose with Left
  and Right, then A. Try changing the tempo, key and rhythm.
* **D-pad** moves the cursor. **A** adds or changes a note and
  A on the same pitch removes it. **L1 / R1** switch parts.
  **X** plays or stops. **Select** adds or swaps pages. **L2 / R2**
  undo or redo. **Start** in the grid saves to this island.
  **B** backs out. In the world **L2** switches the box unless a
  receiver above it controls the music.
* Plank, glass and brick beneath the box have separate songs. All
  other bases use Home. Stay within three blocks horizontally and
  two vertically to hear the closest playing box. Music volume is
  in Settings.
* In **Tools → Record Case**, use **Y** to keep a draft on your
  device. Name it and press Start. **X** listens, **A** loads a
  record into the grid and **Select** asks before deleting. Back up
  `records-a.lwm` and `records-b.lwm` with the profile when present.
* In co-op, if somebody else saves first, **A** combines the edits.
  For overlapping changes **A** favors yours and **Y** favors the
  other player's. **X** loads the island version. **B** keeps your
  draft. Review the grid and press **Start** to save. Time keeps
  passing online, so edit in a safe spot.

## Sunbrace

For a quick round with no island, press **X → X → A** at the title.
Turn with the right stick or tap **A** to face a wisp. **Tap B** as
its eyes flash. Release B before the next catch. Aim for the gold end
of the bar to heal a heart and get a stronger return. Catch six within
90 seconds. Press **Start** to pause, **A** to resume or **B** to leave.
**X** switches back to the ordinary fight before a round begins.
The best run and four ordinary ring times live in `ring-records`.

Carry two copper and one glass. Press **X → X → Up → A** in the field
to fit a Sunbrace. Face ordinary night wisps on foot beyond camp light
in Expedition or Dusk Rush before dawn is restored. The mirror stays
folded in water, on a ride or while fishing. Keep using **R2** to hit
or mine and hold **B** to guard edges or dive. Make six catches on
one island to unlock Daybreak under **X → X → Y**. Practice scores are
separate.

## Steady Hands

Open **X → R2** on the Pack tab. Up and Down browse belts. **L1 / R1**
switch between four presets and six personal slots. Pink marks an
empty stack. Teal marks the saved starting slot. Left and Right choose
a starting slot for this trip. **A** equips the belt and returns to
single-block placement. Release both triggers, then try **L2** with a
plank selected. Items come from the current island's Pack.

**X** copies your current belt. **Y** edits the selection. In the
editor, **L1 / R1** change slots. Pick an item with the D-pad, then
press **A** to pin it and advance. **Select** marks the starting
slot. **X** opens the keyboard. Apply the name with **Start**. **Y**
changes the destination slot and **Start** saves. Press **Select+R1**
on the shelf to remove a layout. **Start** confirms removal or
replacement. **B** goes back.

If the camera drifts, try **Settings → Y → X**. **L1 / R1** select
a stick. Press **Y**, release the stick and hold still until the bar
fills. Compare the raw gold outline with the teal game response. Up
and Down choose a setting. Left and Right change it. Raise Dead Zone
to ignore drift, lower Full Tilt to reach full speed sooner or raise
Fine Control to slow small turns. **X** resets just the selected stick.
**A** saves both. **B** cancels the measurement or discards the edits.

Keep `settings`, `belts-a.lwb` and `belts-b.lwb` with the profile.
The belt files alternate as you save. One file is normal after the
first save. A damaged copy can leave you with an earlier layout. The
four presets work even if the game cannot read either file.

## Lightworks

On a new **Haven** island, press **Select → Down** from Camp to
Glowdeep, **Y** for the mine and **R2** for Prism Vaults. Pick a room
with **L1/R1**, then press **A**. Follow the lights down the west stairs.
Inside a chamber press **Select** for a live map. **Y** highlights a
prism and shows how many turns to make. **B** closes the map.

* Aim at a crystal or its stand. Tap **L2** for a clockwise quarter
  turn. Start at the gold lamp and line up the arrows in Amber Turn.
  Light both sides of Twin Tide together. In Star Loom, set the gold
  prisms first. Each one moves a second prism with it.
* Walk through the gate and use **L2** on the cache. Each cache pays
  once for the island. If the pack is full, free space and come back.
  A solved gate stays open. In the chart of a claimed room, **Y**
  goes to the plans and **A** shows the way out.
* With all three caches claimed, press **X → X → Y** in play.
  Wear **Lamplighter** with **A** to carry a light on your travels.

Try the Sun Arch from the Twin Tide kit. Press **Start → L1**, then
use **L2/R2** to reach Lights. Pick the arch, **X** to rotate, **A**
to select and **L2** on level ground to build. Turn the front left
prism once with **L2**. Cut the beam to close the door. It waits
until the doorway is clear.

Build your own relay with Sun Lamp, Turn Prism and Receiver. Keep each
straight run within 24 blocks. Light passes through glass and water.
A receiver goes on top of a door or music box. Mining your light parts
returns both ingredients. Up to 192 parts fit on an island including
the 18 inside the vaults.

To add the rooms to a saved island, choose **X** in World Select and
an empty destination. If needed, use **Select** to add Glowdeep and
**Start** to return to Copy World. Turn **Prism Vaults On** with
**R2** and press **A**. A conflicting dig, occupied space or active
route can block the addition. Choose **R2** again to skip it.

## New Trails

**Start with a saved classic island.** In World Select press **X**.
Choose an empty slot, then press **Select** on Copy World. Use **Up**
and **Down** to inspect the island. **A** toggles villages, Glowdeep,
the lagoon, Fern's grove or the four courts with their parcels.
**X** selects every clear area. A pink row shows a conflict, including
coordinates when known. Skip it to keep the affected area as it is.

**Start** returns to the copy preview with your choices. **B** cancels
the review. You can add the railway with **Y** if the copy has Glowdeep,
or choose a larger world with **X**. Press **A** on Copy World to make
the new slot. The source stays untouched. A new island already has
the five activities.

**In any world**, press **Select** for the surface Atlas. Use **L1**
or **R1** to browse. **X** tracks the selected place. **A** starts a
personal waypoint. **R2** on this map turns the trail lights on or off
for this device. The route follows dry ground, stairs and open doors.
A winged light marks turns. A double note sounds on approach.
If the map shows **Compass**, check for water, a steep drop or a
blocked passage. For a tracked destination across the sea, head to a
ferry and use **Select → Select+L1 → X** to ride and keep the route.

**Try Cedar Weir in Haven.** Select the court, track it with **X**,
then use **B** to play. With planks selected and the Single plan,
stand at the edge of the canal. Aim at the lit corners on the far blue
tile and tap **L2**. Fill all three spaces, working back toward your
feet. Ring the bell and turn back to the gold seal. Both use **L2**.

## Name a world and visit Cloud Harbors

Press **R1** at the title. At an empty slot press **Select** to name
your island. Use the D-pad and **A** to type, **X** to erase and **Y**
for a space. **L1/R1** switch to the seed. **Left/Right** select a digit,
**Up/Down** change it. **Start** applies and **B** cancels. Choose
**Play World** to begin. To rename an island later, its owner can press
**Start → R1 → Select** in the world.

From camp press **Select → Select+L1**, choose an outer shore, then **Select+R1** for
its pilot and **X** for the ferry. At the pier use **Y → A** to board.
Dawntide has a mirror puzzle, lily pad jumps and an ice maze. Wild Bloom
has diving, a hedge maze and timed vents. Four other charts mix them.

Find three lights per course. **Select** opens the course card. **B**
resumes, **X** restarts and **A** returns to the pier. **Start** lets
you save in the middle of a run. The Dusk Rush clock keeps ticking
during courses. For a relaxed first visit try Haven or Expedition.

The first clear unlocks an air dash. Jump then tap **Select+L1**. Clear a
second course to land safely from any height. Clear all three to use
the ferry outdoors on dry land.

To add harbors to an older four-island world, use **X** on its slot,
choose an empty destination and press **X** to add Sky Ports to the
copy. Confirm with **A**. Keep the original slot for rollback.

## Visit a village for supper

For a first trip in **Haven**, press **Start → L1** to open Build
Plans. Select a locked gift near the end of the list. **Y** tracks
the next step. A tracked recipe opens first in the cookbook.

* Give **four cut stone** to the grower and **three glass** to
  the baker in the same village. Face the resident and use **Y**
  to talk, then **A** on the request. The windmill pumps water to
  the gardens and the bakery ovens make three pies per batch.
* Face an idle glazed oven. **L2** starts ordinary pies. **Y**
  opens the cookbook. Change dishes with **Left/Right** and choose
  a fish with **X** for Reef Pot. Press **Y** for slower timing.
  **A** starts cooking. Tap **A** in gold three times. There is
  no time limit. **B** cancels without spending, even at the end.
* Eat with **A** or eat and track a resident with **X**. One plank
  and the listed ingredients buy a meal lasting two minutes plus
  30 seconds per star. A fresh meal replaces your current effect.
  Bring a taste to a friend before time runs out. Face them and
  press **Y → R1**. Keep your effect and learn a permanent plan.
  Press **R1** again for a look at it. **B** goes back.
* Take Berry Bun to Moss for a mill or Sun Toast to Sol for a pie
  shop in the west. The third village request unlocks Reef Pot.
  Take it to Ivy in the east for a gallery with five fish displays.
  Light the night market to learn Moon Tart. Kio in the east teaches
  you to build Moon Stage. Play the music box with **L2**.
* Use **Start → L1** to build a gift. If you play together, both
  players learn it. Make all four meals to unlock Pastry Chef in
  **X → X → Y**. Turn with the bumpers to see your hat stitches.

## Ride the Lantern Line

1. Start a fresh Haven island. In play, press **Start**, release it,
   then press **D-pad Left**. Press **A** to track the depot. Follow
   the compass to Glowdeep and take the lit stairs down. At the fork
   follow the lights to the wooden platform.
2. Stand still on the stop and tap **Y** to board. Tap **L1** to set
   the first turn. **A** sets off at cruising speed. Hold **R2** to
   go faster. Tap **L2** to stop. Press **A** to set off again.
3. Drive through the three flying letters and return to the depot
   in one trip. At successive switches try **L1 → R1 → L1 → L1 → Up**.
   Wait for the previous choice to clear before setting the next.
   Orange arrows mark bends that the cart takes on its own.
   Check **Set** against **Mail Route** if you take a wrong turn.
4. **X** stops and reverses, **Y** sounds the whistle and **B** steps
   off, ending an unfinished run. Use the right stick to look around
   and **Select+R1** to center. Try **Start → X** for the chase camera.
   **Select** on the rails opens the map. **Y** turns the page.
5. After finishing, look for the Conductor outfit and your medal.
   To walk back up, step off with **B**, stand on the line and press
   **Select → L1**. Follow the lights through the mine to daylight.

**Returning players** can keep building in their existing islands.
For the mail route on an older Glowdeep island, select the occupied
slot in World Select. Press **X** to copy, **Y** to add the Lantern
Line and **A** on an empty destination. In the new copy a wild grazer
in the way can move to open pasture and a sleeping wisp to a dry perch.
If a tunnel would disturb a build, a player, a companion or a quest
character, the copy stops. The original stays unchanged. Use a new
island or turn the option off to copy as usual.

**Build your own line** on any island. On foot, open **Start → Left
→ X**. Cedar Rail uses one plank, Rail Run uses five, Sun Rail adds a
sunstone for a boost, and Bell Stop adds a lamp for an automatic
stop. Connect track at the same height with two free blocks above.
Leave build mode before boarding.

## Try an outing

In a world, press **Start**, release it and tap **Right** on the D-pad.
Choose an outing with **Up/Down**. **A** tracks it on the compass and
**X** uses its shortcut. **Y** opens rewards. Press **B** to go back
or **Start** to play. You earn stamps even with tracking off.

* For a short trip on Haven choose **Twin Lights → X**. Follow the
  lit stairs and feed each glowmoth one berry with **L2**. The route
  leads you back up when you finish.
* Try **First Catch** at the pier or **Trail Friend** near camp. See
  the other pages for building, canal repairs, mail, photos and dawn.
  Stamps stay with the island. Use local play for the three photos.
* At three stamps, press **Y** in Outings and choose **Trail Tent**.
  **A** shows the plan. **Y** finds supplies and **X** turns it.
  Choose with **A**, aim at level ground and tap **L2** to build.
  Use **L2** at the bedside to return here after a fall or other
  defeat. Use the bookshelf for a tip.
* Six stamps unlock the **Glass Spire**. Hold **A** to climb.
  Read the clock with **L2**. At eight stamps your wrist and pack
  show the gold crest. Both plans are available immediately in Creative.

## Find a grazer and build a den

* **Select → L2** shows grazers in your world. Use **L1 / R1** to
  browse and **X** to track one on the compass. Find it in person
  to give orders. Fern has a sprig and a story of her own.
* Face a wild grazer and press **Y → A** to make friends for a berry.
  You receive a fleece unless the grazer is resting after a trade.
  **Y** opens care. Use **Up / Down** and **A** to choose, **B** to
  leave, **X** to rename and **Y** again for tips. On **Collar**,
  **Left / Right** preview colors. **A** confirms.
* Choose **Search** and follow the gold dust. Tap **L2** on the
  grazer at the gold marker for two copper. Walk 16 blocks together
  to search again. After one find, berry trades give two fleece.
  After three, future treasure doubles. Leave a clear, dry path
  and stay within 24 blocks. Each player can lead one friend.
* Choose **Build a Den** in care. The Grazer Den plan under **Start → L1**
  also works. Press **A**, aim at flat ground and tap **L2**.
  Allow 3 × 3 blocks, 16 planks, one lantern and one fleece.
* Stand on the middle mat and aim at your grazer. Choose **Y → Set Mat**,
  then leave by the other end. A friend at home with a roof two to five
  blocks overhead earns a fleece each dawn, up to three. **Y → Take
  Fleece** collects it. **Go Home** sends a nearby grazer back.
  Use **Free Mat** before mining or undoing an assigned mat.

## Fish at the pier

**Start → R2 → Tide Log → A** opens the Tide Log. Use **Left/Right** to browse,
**X** to track a fishing spot, **A** to equip seeds and **Y** for tips.
A route leads to open water and leaves your saved waypoint alone.
You can also press **Y** on Sunfin Pier in the atlas.

1. Follow the boardwalk south from camp to the end of the pier.
   Look down at open water at least two blocks deep. With seeds
   selected, the prompt names the local fish. **Y** opens its page.
2. Tap **L2** once to cast. Wait for the splash and moving marker.
   Tap **L2** again while the marker is visible. The whole bar lands
   the fish. Gold doubles the score and puts your catch in the top third
   of its size range. Changing belt slots cuts the line. Craft four seeds
   from a berry for more bait.
3. During daylight, cast toward the mangroves on the west side for
   Leafskip, straight out for Sunfin or toward the eastern reef for
   Glass Ray. At night, fish anywhere around home for Moon Eel.
   Each of the three outer islands has its own catch around the clock.
   The six charts offer ten species in all.
4. Two kinds unlock a wider gold zone. Three give everyone a reusable
   lure. Keep seeds selected to fish with an empty seed stack. Four
   unlock the Mariner outfit in **X → X → Y**. Seven add a brass sun
   to its hat. Your crew shares the log and unlocks. Each player keeps
   a separate basket and last measurement.
5. Stack glass on a lantern, aim at the glass and press **Y**.
   **A** displays a fish or swaps it with one in your basket.
   **X** takes it back. Empty a tank before mining either block.
   Each world holds up to 16 occupied tanks. My Plans copies
   the structure and leaves the fish in the original.
6. With seeds selected, look at the oven to see which fish will cook.
   **L2** uses one fish and a plank for two trail pies. The oven picks
   the most plentiful kind first. Display your favorites to keep them.

## Explore with the Field Lens

In a local world, press **Start → R2 → A**. Aim with the right stick and
fine-tune with the left. **L1/R1** zoom, **Select+L1** turns the lens toward you
and **Select+R1** resets. The D-pad changes brightness vertically and color
horizontally. **Select** hides the guides. **A** saves, **X** opens
the album and **Y** shows habitat hints. **Start** resumes play.

Photograph 2, 4, 6 or 8 different subjects to earn the Jay Roost,
Apiary, Tide Hut and Star Loft. Open **Start → L1** to build them.
Creative has every plan. In **Settings → HUD**, choose Field, Quiet
or Text. Quiet stows the belt after three seconds of inactivity.

## Take a court challenge

Use **L2** to take a seal. Aim at the altar lamp and press **Y** or
open **Select → Right → Y**. Choose a court, then press **X** to
track it. At the altar, **A** begins or joins a two-minute challenge.
Only participants are targets. Haven and Creative give three chances.
Expedition and Dusk Rush use real health. Hold **R2** to strike the
guardian. Hold **B** before **R2** to mine during combat.

Jump the ice ring, step sideways from the beam, leave the pink circle
or move diagonally away from the roots. A gold opening rewards quick
strikes. Return to the guardian journal and press **A** to leave a
fight or **Y** on a completed entry to stow or wear your relic.

## Build a base

Press **Start → R2 → Builder → A** on a solo island. Choose a block with the D-pad.
**Y** shows its recipe or where to find it. **X** opens the 62 plans.
Choose one with **A**. Walk while holding **L2** to place a line of
single blocks on the same plane. For a plan, tap **Y** to rotate it.
**Left / Right** undo and redo unchanged placements. **X** reopens the
palette. **Select** returns to regular play. Undo history ends when you
leave or open the island for co-op.

Try a Waygate in Creative. Build two on flat ground. Keep the openings
clear, aim at the glow or a post, and press **L2**. Check the route on
the map. **A** travels and **X** marks the destination for later.

## Keep your own plans

Press **Start → L1 → Select+R1** in a world. My Plans has 16 slots on your device.
You can design in Creative and take the plan to a different island.

1. Pick a slot with **Left/Right**. Press **X** to capture a build.
   Aim at one corner and tap **L2**, then tap **L2** at the opposite corner.
   To select empty air, adjust the second point with the **D-pad** and
   lower or raise it with **L1/R1**. **Select+R1** starts the box again.
   Hold **R2** to widen your view while marking or building.
2. Press **Y** to review. **Up/Down** scrolls the materials.
   **Y** names it, **Start** accepts the name and **A** saves.
   Replacing an occupied slot requires a separate **Start** confirmation.
3. On a saved plan, press **A**. Aim at the top of a solid block.
   The gold square anchors the build. **Y** turns it, **Select+R1** mirrors it.
   A pink preview explains what's missing or in the way.
   Tap **L2** once to place. **X** returns to My Plans and
   **Select** exits. In solo play **Left/Right** undo and redo.

Each plan holds up to 60 blocks in an 8 × 8 × 8 box. Include both door
halves. Leave liquid, wild berries and landmarks out of the design.
Air and water stay at the destination wherever the plan has a gap.
Ovens start empty, doors start closed and fruit grows from fresh plants.
A copied vault requires a vault and uses the destination island's storage.

Outside Creative, the builder pays from their own pack. In co-op the
host checks the aim, site, occupants and materials. Both devices need
5.4. The host saves the building with the world. Names and the rest of
the library stay local. Back up both `plans-a.lwp` and `plans-b.lwp`
with the profile when present.

## Trail Posts

A sign belongs to your island. It points to a favorite fishing hole,
a garden or the way back to a home you built. You can share up to
12 signs across the whole map, including the outer shores.

1. Choose **Haven** and stand near camp. Press **Start → L2** to see
   Trail Posts. **Y** opens the three-block plan. With an empty list
   you can also press **A**. Press **A** in Plans to equip it.
2. Look down at level ground a few blocks ahead. When the outline is
   teal, tap **L2**. Each post costs two planks and one lantern.
   Stacking the same blocks by hand works too.
3. Aim at a plank or the lantern and press **Y**. Use **Left/Right**
   for presets or **X** to write up to 15 characters. In the keyboard,
   press **A** to add a character, **X** to delete and **Y** for space.
   **Start** applies the text to the draft. **Down** moves between
   name, crest, dye and compass direction. Press **A** to save.
4. Put a second post near the woods. Open **Start → L2** again and
   use **Up/Down** to select your first post. Press **Select+R1** to zoom in
   on a 32 × 32 area. **X** shows the selected post on the Atlas.
   **Y** there returns to the list. **A** in the list tracks the post.
   Look for the compass and trail lights on the walk back.

You can edit a sign in person with **Y**. To remove it, press **Select+R1**
in the editor and confirm with **A**. The structure stays in place
and can now be mined. The sign protects its three blocks until cleared.
If a crew member changes the sign while you have it open, press **B**
and aim again to review the new version. Each player can still use
their own waypoint separately.

## First five minutes

* Start **Games → Lumenwild**. The title should show **6.4**.
* **Settings → Y** shows live stick and trigger levels and button labels.
  **A** plays the hurt cue. Raise **Sound Effects** in Settings if muted.
* Press **L1 → A** to learn the controls on a new island.
* Press **X** at the title to practice. Hold **R2** with the first violet
  wisp in the reticle. Its three health bars should disappear one hit at
  a time. **L2** places plank cover on a clear tile. **Y** eats a snack.
  Press **Start** then **B** to leave. Practice uses no save slot.
  Before starting, use **L1 / R1** to try the Gale Bell, Star Rod or Tide
  Ward. On an island, use **X → X → R1** for Charms. **A** makes and
  equips a charm, or switches to one you own. The little meter beside
  the belt shows how long until it is ready again.
* For [Lantern Watch](#lantern-watch), press **X → Y** before the first attack.
* **Y** at the title opens Sky Trails. Press **A** for Lantern Loop.
  **R2** boosts forward, **L2** brakes, **R1** climbs and **L1** dives.
  Steer with the right stick or press **X** to turn toward a gate.
  **Start → B** leaves the course. Title flights use no island slot.
* **Start** on the title previews the last island. Press **A** to resume.
  **R1** on the title finds an empty slot. Confirm
  **New World** before starting. Try **Expedition** for the story or
  **Haven** for peaceful gathering. Left and Right on Seed change the
  landscape. Pick **Play / Resume**.
* Move and look with the sticks. Hold **R2** to attack or mine. **L2**
  uses or places. D-pad **Right** and **Left** also work. **A** jumps
  and swims up. **B** guards edges and dives. **L1/R1** change slots.
  **Y** talks to a resident or eats when facing away. **X** opens the
  pack. Press **X** again for gear, then **Y** for outfits. D-pad **Down**
  opens crafting. **X** pins the current recipe. Down opens that recipe
  again. Press X there to unpin it. **Select** opens the map. Left shows
  the beacon guide and Right shows the journal. In Glowdeep use
  **Select → X** to follow the lights to ore and **Select → A** for the
  exit. Use **Start → Save and Leave**.
* In a conversation, **X** tracks the village request or Pip's trail.
  A gold diamond marks the next resident. A teal diamond with a white
  center means you have enough supplies. **Y** shows tips and **A**
  opens a recipe when available. **B** returns to the list. **A** on
  an offer completes the trade.
* **Start → L1** opens the building plans. **X** turns a plan,
  **L1/R1** change basic materials and **Y** finds supplies. Press
  **A** to select, then **L2** to build. In solo play, press
  **Select+R1** to match a block. In co-op that shortcut rallies your crew.
* The default is **160×120**, range **36**, **Native Sync**. This follows
  the panel at about 55 frames per second. **Half Sync** targets one
  frame every two display refreshes. World time stays at 30 ticks per
  second. For extra headroom on high peaks, set the range to **24**.
* After targeting a wisp, hold **R2** for gentle aim assistance. The
  right stick overrides it. Release R2 before mining behind the target.
  Settings includes manual aim, Select+L1 sprint toggle and solo idle pause.
* Solo worlds pause after 45 seconds without input by default, and
  when the screen turns off. **A** resumes play. Co-op stays live.
  The power button only blanks the panel. Save and leave the world,
  exit the game, and use the system shutdown option before removing power.
* **L2** sets a cot. Use **L2** again at night and confirm with **A**
  to rest until dawn. Expedition needs two food and spends one. Rest
  restores up to four HP. Dusk Rush and shared worlds keep running.
* At zero HP, check the cause of death and press **A** to respawn with
  your pack. Press **Select**, then **X** on Last Fall to find the way
  back. The orange cross is separate from your own waypoint.

## Save a world for friends

**Start → R1** opens Crew in an island. Press **A** to save. **X**
opens your world to up to three guests. Use a trusted network or the
existing USB bridge. Give each guest a separate seat number from 1 to 3.
Keep that number to get the same pack on a later visit. The world
keeps running while hosted. Save before shutting down the host.

Guests can request a save with **A**. Wait for the host confirmation.
For a separate copy on your own console press **Y**, choose a free
slot and confirm with **A**. You keep your character and become host
of the copy. Further changes on either console stay separate. To host
a saved world later, choose **Host Co-op** and its original slot.

## Far Shores

At the title, **R1** offers a new four-island map. Press **X** on an
empty slot to preview the six sets, adjust the rules or choose Compact.
For an existing compact world, **X** opens Copy. Choose an empty slot,
press **X** again to pick the extra islands, apply with **X** and
confirm with **A**. This leaves the original slot unchanged.

Press **Select → Select+L1** for the ferry and shared trials. **Select+R1** zooms the
home atlas or previews an outer shore's pilot. At camp, an outer dock or a tower, choose your destination and
press **X** to take the ferry. Use **A** to track on foot. Restore all
three towers for flight. At the water surface press **Up** to sail,
**A** to dash and **B** to hop off. Choose **Home → Y** on the ferry
page to race through 14 gates.

## Save compatibility and rollback

Use 6.4 on the host and every guest. Shared checkpoints use wire revision
53. The game reads formats 4–30. Islands with night raids use format 30. Islands with Moonwing Hollows use
format 26. New wide worlds and copies expanded to a wide layout include
the Hollows. Older wide worlds receive them only on a separate copy.
An island without the Hollows can still use its earlier format.
On those islands your first signed Trail Post uses format 25. For an upgrade in place from 7–24, the prior checkpoint is kept
as `isleN.lw.pre51-<checksum>`. Keep this file with the whole profile.
Browsing posts or placing an unsigned stack does not require format
25. Clearing all the signs keeps the edit history for rejoining players.

On islands without sign history, calling a hatchling or changing water
or headroom in a turtle cove saves the family's locations in format 24.
This keeps building work from moving a hatchling into another swimmer.
For an upgrade in place from 7–23, the game saves the prior
checkpoint as `isleN.lw.pre50-<checksum>`. Keep it with the whole
profile. Looking at the Cove Log and tracking a turtle leave the
island format unchanged. On an island without saved turtles, placing a
race part or Tidal Deck uses format 23. An upgrade in place from
7–22 to 23 keeps the last
save as `isleN.lw.pre48-<checksum>`. Keep this with the whole profile.
Removing a course keeps its records. On islands without race parts
or Tidal Deck, inviting the first Lodge guest uses
format 22. An upgrade in place from 7–21 keeps the last save as
`isleN.lw.pre47-<checksum>`. Keep this with the profile even after
guests leave. Otherwise an island song uses format 21,
even if you later reset the music. The first upgrade in place from
7–20 to 21 keeps `isleN.lw.pre46-<checksum>`. Keep the old checkpoint
with the profile. Saving just a personal record leaves the island
format unchanged. Otherwise, equipping the first Sunbrace on an
island uses format 20. The first upgrade in place from 7–19 to 20
keeps `isleN.lw.pre45-<checksum>`. Keep it with your profile.
Without a Sunbrace, new islands, copies with Prism Vaults
and islands with your own light parts use format 19. On the first
upgrade in place from 7–18 to 19 the game keeps
`isleN.lw.pre43-<checksum>`. Keep that file with your profile.
Without Lightworks, adding areas to a copy in New Trails
uses format 18. Your source remains in its original slot. On other
islands, serving a cookbook dish uses format 17. On the first upgrade in place from 7–16 to 17, keep the archive
`isleN.lw.pre41-<checksum>` with your profile. Cooking ordinary pies
keeps the existing format. Without a cookbook meal, new islands
with the Lantern Line and
islands where you lay your own rails need format 16. On the first upgrade
in place from 7–15 to 16 the old save is kept as
`isleN.lw.pre40-<checksum>`. Keep that archive with your other backups.
An island with companions and no rails uses format 15.
An upgrade from formats 7–14 to 15 saves the prior island as
`isleN.lw.pre38-<checksum>`. Keep that archive with the profile.
Islands without rails, companions, Tide Log records, journal entries,
charms or guardian progress can still use compact format 7 or expanded format 8. Charms
use format 9. Starting a guardian challenge upgrades a slot to format
10. Recording a subject uses format 11. The first journal upgrade keeps
the previous version 7–10 save in a pre34 archive. Keep pre31, pre33
and pre34 archives. Naming an island uses format 12. Worlds with cloud
harbors use format 13. Keep pre35 archives alongside earlier backups.
Formats 12 and 13 need 3.5 or newer. Fish in old baskets count as Sunfin.
New fishing records, occupied tanks and lines for species other than
Sunfin use format 14. The first upgrade from 7–13 to 14 keeps the
previous save as `isleN.lw.pre37-<checksum>`. Keep that archive.
Back up `field-*.bmp`
with your profile. Each album holds twelve photos, about 2.64 MiB.
Photos stay on the original device when you copy an island.
The update keeps the original terrain and altars on existing islands. For
bell trials and lost parcels use New Trails on a copy or start fresh.
Keep `journeys`, `list-N.lwb` for each pinned build list, the personal
plan library and `sky-trails` in the profile backup. They store the
last slot, guide preferences, flight times and replays separately from
island saves. A missing record leaves the islands playable.

On the first write to a pre-7 island, the game archives the original as
`isleN.lw.pre18-<checksum>` beside the save. Keep this file even after
several successful checkpoints. Builds before 1.8 cannot read a format 7
save. To roll back, close the game, archive the current 6.4 profile
separately, then restore the matching pre-update game and profile
together. Reverting the whole profile returns progress to the time of
the backup. Keep the new profile for later use with 6.4.
