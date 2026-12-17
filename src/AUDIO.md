# Isles audio

[Hear the 5.4 camp lessons](../measurements/camp-lessons.mp4) with the in-game mix.
To check the handheld speaker, open Settings, press **Y** for Controller
and press **A** for the hurt sound. If button testing is active, press
**Y** to end it first. Check the SFX level if the cue is silent.

[Listen to the effects in isolation](../measurements/forge-foley.mp3). The first
five sequences are footsteps on grass, planks, stone, snow and water. Starting
at 10.3 seconds, each sequence plays three strikes, a break and a placement
for cedar, stone, earth, glass, copper, sunstone, sand and brick.
The metallic, crystal and ceramic hits layer a quieter delayed sample
over the first impact. Break sounds also vary by material family.

## Trail Friends

A soft bleat, a short whistle and a collar bell are generated in the
game. Listen for the whistle when a friend sets out, then follow the
gold dust and the bell to its find. The effects use the SFX control.
Opening the grazer list is a local menu action. It does not replay
a saved island's last call or treasure cue.

## Credits and source

The bank uses CC0 recordings from [Kenney Impact Sounds](https://kenney.nl/assets/impact-sounds),
[Interface Sounds](https://kenney.nl/assets/interface-sounds),
[RPG Audio](https://kenney.nl/assets/rpg-audio) and the bubbles from
[artisticdude's RPG Sound Pack](https://opengameart.org/content/rpg-sound-pack).
The [source mirror](https://github.com/Mcamento8/open-game-sfx-index/tree/34bbe8b525b5ceff3804915ea745532af11f6055)
includes the pack credits and license information. The score and wind are synthesized locally.

## Reproduction

The normal build embeds isles.bank and needs no additional packages.
For new samples, run the following in src with Python, NumPy and FFmpeg.

```sh
revision=34bbe8b525b5ceff3804915ea745532af11f6055
mkdir -p build/audio
curl -fL "https://codeload.github.com/Mcamento8/open-game-sfx-index/zip/$revision" -o build/audio/source.zip
unzip -q build/audio/source.zip -d build/audio
python3 make_bank.py "build/audio/open-game-sfx-index-$revision"
```

Commit clips.h and isles.bank together. The generator trims silence, tapers
tails, normalizes the peak, removes duplicate recordings within groups and
stores raw little-endian 16-bit mono samples at 22050 Hz. The sampler draws
each group without replacement, avoids a repeat at each refill and varies
playback speed and level. No game simulation state is used for shuffling.

After running the test suite, render the listening sample with

```sh
SDL_AUDIODRIVER=dummy build/foleytest build/foley.raw
ffmpeg -f s16le -ar 22050 -ac 1 -i build/foley.raw -b:a 96k ../measurements/forge-foley.mp3
```

## Market day arrangements

[Listen to the region reel](../measurements/regions.mp3). Each segment
is eight bars (19.2 seconds). The sequence is the island, west village,
east village, cavern, coast, high ridge and music box. The arrangement
changes at the next bar boundary. Existing notes finish their envelopes.

The music box overrides the location while in range. The cave arrangement
uses the low register below Y13. Ridges start at Y24. At other elevations,
village music takes priority over water. Outdoor birds, cave droplets and
coastal surf use the effects level. Their random sequence is separate from
gameplay and the music clock.

To reproduce the music reel from src after the tests, run

```sh
build/scoretest build/regions.raw
ffmpeg -f s16le -ar 22050 -ac 1 -i build/regions.raw -ss 76.8 -t 38.4 -af 'afade=t=out:st=37:d=1.4' -b:a 96k ../measurements/forge-music.mp3
ffmpeg -f s16le -ar 22050 -ac 1 -i build/regions.raw -ss 307.2 -b:a 96k ../measurements/regions.mp3
```

## Diving in 1.0

The listener follows the player's eyes in both camera modes. Diving
fades out surface wind, rain and wildlife. The mixer softens high
frequencies across music and effects, then restores the dry mix on
surfacing. Paired bubble sounds replace surface footsteps underwater.
In Expedition and Dusk Rush a rising two-note warning plays when the
air meter reaches its final three seconds. These cues use the SFX level.

The desktop foley test checks attenuation after the filter settles and
verifies that the dry path recovers the original sample level.

## Island sounds in 1.1

[Hear the isolated nature layer](../measurements/wildlife-1.1.mp3).
The clip uses SFX level 8 with music and wind omitted. Each scene runs
for five seconds followed by a one-second fade and rest.

| Start | Scene |
| --- | --- |
| 0 s | Daytime birds alternate between three phrases. |
| 6 s | Gulls call over breaking surf. |
| 12 s | Short cricket pulses repeat in groups after dark. |
| 18 s | Cave droplets ring out singly or in pairs. |

The audio callback varies pitch, spacing and phrase length independently
of world generation. Rain suppresses new outdoor calls. The surface layer
fades away indoors and underwater. The desktop foley test checks each
scene for output, level, fade to silence and unchanged simulation RNG.

## Night market in 1.2

The [desktop trade replay](../measurements/fair-1.2.mp4) includes the
eighth arrangement. A bell answers a lower reed melody over a syncopated
drum pattern. Music changes on a bar boundary when a completed village
opens its fair at night. A nearby active music box takes precedence.
The score test renders 64 beats of each arrangement and compares their
audio checksums. The final hand-in adds two delayed glass and chime
accents to the village completion sound.

## Copperleaf Grove in 1.3

[Hear Fern’s feeding and discovery cues in the desktop replay](../measurements/grove-1.3.mp4).
A successful feeding plays a rustle and a low chime. The dig ends with
two rising chimes. Both cues follow shared guide progress within twelve
blocks. Picking ripe berries layers a short rustle and a delayed pack
sound. Flowering and ripening stay quiet.

## Fighting and taking damage in 1.8

[Listen to a three-hit encounter, incoming damage and defeat](../measurements/duel-1.8.mp4).
The virtual pad controls a real play session starting from a prepared
island with two wisps. Hold R2 to repeat strikes. A swish plays as the
arm moves. Only a confirmed hit adds the thud and crystal sound. A
finishing hit adds two rising notes. Nearby crew hits get quieter with
distance. Taking damage has a heavier, lower sound, with bubbles
underwater. Three descending notes mark defeat.

On a console, check the **SFX** setting and open **Settings → Y → A**.
The controller page plays the same hurt cue without changing an island.
The page reports a muted mixer or an unavailable device. The title's
**X** practice ring lets you hear all the cues without opening a save.

`foleytest.c` renders a swing, hit, finishing hit, hurt and defeat with
music off. It checks for distinct waveforms, minimum activity, clipping,
duplicate events and mute. `dueltest.c` also counts the events in the
normal SDL loop. Both run in `sh src/test.sh`. These tests cover the mix
up to SDL. Hearing it through the Tekko speaker still needs a device.

## Court music and signals

[Hear four guardian encounters](../measurements/guardians-3.3.mp4).
Circle of Bells uses the island pulse with a broken fifth and a drum
accent on beats 1, 4 and 7 of eight. The music changes on a bar line.
Only someone who joined the encounter hears the battle arrangement.

Six synthesized samples join the six charm notes. A rising fifth and
a short final tick lead into the attack. The courts have distinct
ice, owl, spray and bark sounds. A short metallic tone signals the
one point of damage that gets through a guard. A pair of high notes
marks a full-damage opening. A first clear and a successful rematch
both close with five notes. Sounds follow changes in confirmed state,
including when a guest receives several ticks together.

The hardware checks verified SDL opening the ALSA device, a running
playback stream and nonzero output. The recordings come directly from
the desktop mixer. They cannot establish acoustic balance at the
handheld speaker.
