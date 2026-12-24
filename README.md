# VIPoolLimit

A small mod for GTA VI 1.0.2.1 running under [VODKA](https://github.com/skuza-oss/vodka). It keeps the frame rate steadier by adjusting the draw distance, the level of detail and off-screen streaming while you play, instead of leaving them at one fixed setting.

[Описание на русском](README.ru.md)

**Early test version.** 1.6.2 has not been run in the real game yet, 1.6.1 has had about 25 minutes there, see [What has been tested](#what-has-been-tested).

**Download 1.6.2:** [6 GB](https://github.com/demetrius1313/VIPoolLimit/releases/download/v1.6.2/VIPoolLimit-1.6.2-6GB.zip) · [8 GB](https://github.com/demetrius1313/VIPoolLimit/releases/download/v1.6.2/VIPoolLimit-1.6.2-8GB.zip) · [12 GB and more](https://github.com/demetrius1313/VIPoolLimit/releases/download/v1.6.2/VIPoolLimit-1.6.2-12GB.zip)

## The problem

A fixed draw distance is a compromise in both directions. It is too long for a crowded district, where frames come late, and too short for an open road, where the card has time to spare. Card memory behaves the same way: once it runs out, data moves back and forth over the bus and the game stutters.

## How it works

The mod watches two things: the frame time and the card memory.

### Draw distance follows the frame time

Twice a second the mod works out the real average frame time from a counter the game updates every frame.

- Frames late for one second: the mod gives up one step or several. The later the frames, the more steps at once.
- Frames on time for ten seconds: the distance grows back in small steps, up to 100 %, the distance of the console. To grow past the distance VODKA had set, the card must also have memory to spare.
- If a step up made frames late, the next attempt waits longer, up to 160 seconds, or 20 below VODKA's setting. This keeps the picture from pulsing.
- When the cap set in VODKA is out of reach (say 120 at a real 36), the mod holds 60, 40 or 30, whichever the card can do. Otherwise it would cut the picture for nothing.
- A single hitch does not restart the count, it only sets it back a little.
- Nothing changes in menus or while the world loads.

What is hardest to notice goes first:

| Steps | What changes |
|---|---|
| 0 | Everything as on the console |
| 1–6 | Objects the developers themselves marked as less important disappear sooner (100 → 70 % of their distance), detailed models give way to simple ones sooner (100 → 70 %), far cars lose small detail, the smallest far objects disappear. Large objects stay |
| 7–14 | The distance itself: 100 → 68 % |
| 15–20 | Distance 68 → 50 %, while detail nearby comes back a little |
| 21–22 | More small objects disappear |

The limit of the profile (`min`) can stop the mod earlier.

### Models out of view give way first

The game scores every model before loading it: about 1 to 2 when it is out of view, 6 to 8 when it is in view. When card memory runs short, the mod raises the score a model needs, so far models *behind the camera* are no longer kept. Models in view score well above the threshold and are not affected. When memory frees up, the threshold goes back.

VODKA has its own protection, which thins far textures *in view*. It starts before the mod does, with 550 to 600 MB left. The mod frees memory from what you cannot see, so that VODKA has to touch textures less often.

### What it changes

21 numbers in the game's memory: the distance scale, the distance of detailed models and of single props, the detail of cars, the small-object size, two loading thresholds and 14 distance factors of less important objects. It does not change the game's code, the game's files or VODKA's files. At start it compares the game's code at every place it relies on. On a different build it does nothing.

## Which package to take

The DLL is the same in all three. Only the settings differ.

| Package | Shortest distance | Trims models out of view when less than this is left | Largest trim (props / detailed models) |
|---|---|---|---|
| `6GB` | 50 % | 250 MB | 50 / 60 |
| `8GB` | 65 % | 300 MB | 75 / 100 |
| `12GB` (and more) | 80 % | 400 MB | 100 / 200 |

## Install

1. Download the archive for your card (links at the top) and unpack it into the folder with `vodka.exe`, so that both files land in `mods`.
2. If you have an older `GtaPoolLimit.dll` in `mods`, delete it: that was the name of this mod up to 1.4.
3. Start VODKA as usual. Leave **Draw distance** in F10 alone: the mod controls it now.
4. After playing, look at `mods/VIPoolLimit.log`. It lists every change and its reason.

To remove the mod, delete `VIPoolLimit.dll`. To pause it while playing, set `auto = 0` under `[distance]` and `[offscreen]` in `VIPoolLimit.ini`; the file is read again every two seconds.

## Measure it yourself

Stand in a heavy place and press **Ctrl+F11** (or set `test = 1` under `[distance]`). For two and a half minutes the mod switches between three distances in turn: the console's, VODKA's and its own shortest. The outcome is in `VIPoolLimit.log`, in the `test result` lines: the frame time of each, so you can see whether a shorter distance helps on your card.

## Settings

| Setting | Meaning |
|---|---|
| `[card] gb` | Profile: 6, 8 or 12. 0 = by the memory of the card |
| `[distance] min`, `max` | Limits in percent. `min = 0` takes the limit of the profile |
| `[distance] detail` | 1 = adjust the level of detail too. 0 = only the distance and small objects, as in 1.5 |
| `[distance] fps` | Frame rate to hold, not counting generated frames. 0 = the cap set in VODKA, or 60, 40 or 30 when it is out of reach |
| `[offscreen] prop_range`, `hd_range` | Fixed ranges, used when `auto = 0` |

If far objects appear too visibly, raise `min`. If the mod aims for the wrong frame rate, set `fps` yourself.

## What has been tested

Please read this before expecting a number.

- **Version 1.6 in the game:** 17 minutes in two sessions on an RTX 3060 Laptop with 6 GB (Series S profile, DLSS Performance, cap 30, frame generation 2x). Median of real frames: 29.6 fps at 3500 to 5000 draw calls and 28.3 at 5000 to 6500. 1.5 had 28.3 and 26.4 on the same PC over 21 minutes. One session of 1.6 was clearly better than 1.5, the other about the same: the routes differ, and they matter at least as much as the mod.
- **Less important objects did not work in 1.6.** The mod read their factors before the game had filled them in, saw zeros and changed nothing. 1.6.1 fixes this, and in the game it does switch on.
- **On 6 GB, 1.6 and 1.6.1 did not bring the picture back.** The mod waited for 150 MB of free card memory, which dense districts do not leave, and the distance stayed at 50 % even on an even 30 fps. 1.6.2 returns to VODKA's setting without that condition.
- **RTX 4070 Super 12 GB, 1440p, cap 120:** version 1.5 lowered the distance from 90 to 70 % and frames came no faster (32.7 and 32.7 fps at 5000 to 6500 draw calls, frame generation 4x). There was memory to spare: at most 9.6 of 10.9 GB in use. So 1.6 stops at 80 % on 12 GB and no longer chases a cap out of reach.
- **What the mod adds, measured at one place.** RTX 3060 Laptop 6 GB, a dense district, frame generation 2x, version 1.6.1: 47.7 ms a frame (21.0 fps) at VODKA's 60 %, 43.7 ms (23 fps) at the mod's lowest step. That is about 8 %. The mod softens drops, it cannot bring a heavy scene to 30 fps by itself.
- **Frame generation costs more.** At the same place it took 36.5 ms (27.7 fps) without it instead of 43 ms, and about 300 MB of card memory came free.
- **RTX 3070 Ti 8 GB, cap 60, version 1.5:** there is enough memory. At 1440p with frame generation 2x and textures at `full`, 700 to 900 MB of 7.2 GB were left, at 1080p about 2 GB. Median of real frames: 36 fps at 1080p Balanced with frame generation, 28 at 1440p Balanced with frame generation, 23 at 1440p Quality without it and with VODKA's distance at 100 %. At 1440p Quality with frame generation and full crowds only 66 to 250 MB were left, at 19 to 25 fps. The cap of 60 was out of reach, and 1.5 chased it for nothing. 1.6.1 has its memory limits for 8 GB adjusted to these numbers. The 1.6.1 profile itself has not been run on such a card yet.

An earlier version put a hard limit on the streaming pool, hence the name. It made things worse: the game was refused memory millions of times and stuttered more. That part is gone.

## Build

```sh
pip install ziglang
./build.sh                                                        # the DLL and three archives in dist/
cc -Isrc tests/test_logic.c -lm -o test_logic && ./test_logic     # the decisions alone
```

`tests/fake_game.c` runs the DLL, built with `-DFAKE_VRAM`, against a stand-in for the game.

## Notes

Not affiliated with Rockstar Games, Take-Two or the VODKA project. The repository contains no game code or assets. Meant for single-player. MIT licence.
