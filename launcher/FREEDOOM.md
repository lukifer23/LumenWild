# Freedoom on Tekko One

The Native filter in Game Library lists each installed phase once. Use
**X** from home, then **Left** from All to reach Native. The two phases
use the existing Chocolate Doom engine. FreeDM adds 32 deathmatch arenas and its own save profile. The original shareware game can
coexist with both. Neither phase needs a commercial IWAD.

## Reproduce the installation

Use the [upstream release](https://github.com/freedoom/freedoom/releases/tag/v0.13.0).
Keep the license and credits with the files. The tested 0.13.0 archive
and the two extracted files have these SHA-256 hashes.

```
3f9b264f3e3ce503b4fb7f6bdcb1f419d93c7b546f4df3e874dd878db9688f59  freedoom-0.13.0.zip
7323bcc168c5a45ff10749b339960e98314740a734c30d4b9f3337001f9e703d  roms/doom/freedoom1.wad
a8772e088847032510d97ba2312406a6998f21cbab44d4ff10696faa9c0ecd4b  roms/doom/freedoom2.wad
```

For FreeDM, use the separate `freedm-0.13.0.zip` asset from that release.
The license and credits match the campaign archive byte for byte.

```
b420f13508ef745d7b38e83d15e55e0fc0b09d9a503c96741cddd9773d43f7c9  freedm-0.13.0.zip
d9adc4d792627e7fc47b09067b15486da724010c71dd12831e1cf8e0755b68ad  roms/doom/freedm.wad
```

The paths above are relative to HOME. Use one copy per phase. Back up
`.local/tekko-doom/freedoom1` and `.local/tekko-doom/freedoom2` separately.
Settings are initialized only on first launch. The per-profile
`vanilla_savegame_limit 0` avoids Chocolate Doom's original save size limit.
See the [upstream manual](https://github.com/freedoom/freedoom/blob/master/manual/freedoom-manual-en.adoc).

## Repeat the checks

1. Start with the idle menu. Confirm `appctl status` shows the launcher
   and no running application. Use the supervisor's launch-application
   command for each test and wait for the menu to return between runs.
2. Launch `/home/player/lumenwild-v2/home --verify`. Check the application
   log for the library count and successful screen checks. Each installed
   phase adds one to the previous count.
3. Launch `/home/player/lumenwild-v2/home --freedoom1 demo1` and then
   `/home/player/lumenwild-v2/home --freedoom2 demo1`. Copy
   `/dev/shm/application/application.log` after each run before starting
   the next. Require the correct title and a completed timedemo with
   7117 or 2664 game ticks respectively. The timedemo reports benchmark
   throughput. Normal gameplay runs at 35 simulation ticks per second.
4. Start each phase normally from the library. Verify movement, turning,
   firing, menu navigation, sound, and a save and reload in an unused slot.
   Check the other phase's save list separately. Leave existing slots alone.

## Physical results on the GA36-MB

Chocolate Doom 3.1.1 ran each built-in demo1 from the staged ARM menu
on the handheld with sound enabled. Both returned to the launcher.
The highest resident memory samples were collected about once per
second for up to 120 samples. Phase 1 ran longer than the sampling window.
The final timedemo result came from the supervisor log after completion.

| Campaign | Game ticks | Real ticks | Timedemo fps | Highest RSS sample |
| --- | ---: | ---: | ---: | ---: |
| Phase 1 | 7117 | 4560 | 54.63 | 47,452 KiB |
| Phase 2 | 2664 | 1731 | 53.86 | 57,532 KiB |

The engine recognized the GA36-MB gamepad and initialized SDL OPL.
The installed home menu detected 29 library entries and passed the eight
screen checks. In an isolated ARM run without usable original Doom data,
the menu retained both Freedoom entries and all 26 previous library games.
A second copy of Phase 2 named as Phase 1 failed the Phase 1 checks.

On the installed menu, automated gamepad events selected each of the three
Native entries. Each started with the correct IWAD and an active audio
stream. The supervisor stopped each test and restored the launcher.
Phase 1 logged a warning about a cheat sequence exceeding the vanilla
length limit. Its demo still completed. The following gameplay checks were run separately.

## Controller and save checks

From the home screen press **X**, then **Left** from All. Select the
game with **A**. In the engine use **Start** for the menu, left stick
up/down to navigate, **R2** to confirm or shoot and **A** to go back.
On the Save Game screen, select an empty slot with R2 and confirm the
automatic map name with R2 again. Use Load Game to resume.

The physical tests used automated button and axis events on the Tekko's
GA36-MB input device. A temporary read-only rendering probe captured SDL
frames before presentation. It was only active during test launches.
Testing began with empty profiles for saves. Each run selected New Game,
moved forward, fired, saved through the menu, stopped the process and
started another. The Load Game menu restored the view at the new position
and the ammo count. Firing again reduced the count by one.

| Game | Map | Save bytes | Ammo at start / save / reload / second shot |
| --- | --- | ---: | --- |
| Doom Shareware | E1M1 | 25,350 | 50 / 49 / 49 / 48 |
| Freedoom Phase 1 | E1M1 | 61,342 | 50 / 49 / 49 / 48 |
| Freedoom Phase 2 | MAP01 | 50,894 | 50 / 49 / 49 / 48 |
| FreeDM (solo) | MAP01 | 23,678 | 50 / 49 / 49 / 48 |

The menu with FreeDM passed all eight screen checks and listed 30 games.
The standalone entry starts local play. No peer was connected. These tests
do not assess the feel of the controls, audible quality or every map.
