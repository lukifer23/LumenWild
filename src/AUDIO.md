# Isles audio

[Listen to the effects in isolation](../measurements/isles-foley.mp3). The first
five sequences are footsteps on grass, planks, stone, snow and water. Starting
at 10.3 seconds, each sequence plays three strikes, a break and a placement
for cedar, stone, earth and glass.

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
ffmpeg -f s16le -ar 22050 -ac 1 -i build/foley.raw -b:a 128k ../measurements/isles-foley.mp3
```
