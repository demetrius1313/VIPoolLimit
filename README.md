# VIPoolLimit

A small mod for GTA VI 1.0.2.1 running under [VODKA](https://github.com/skuza-oss/vodka). It keeps the frame rate steadier by adjusting the draw distance, the level of detail and off-screen streaming while you play, instead of leaving them at one fixed setting.

[Описание на русском](README.ru.md)

**Early test version.** 1.6 has not been run in the real game yet, see [What has been tested](#what-has-been-tested).

**Published version 1.5:** [6 GB](https://github.com/demetrius1313/VIPoolLimit/releases/download/v1.5/VIPoolLimit-1.5-6GB.zip) · [8 GB](https://github.com/demetrius1313/VIPoolLimit/releases/download/v1.5/VIPoolLimit-1.5-8GB.zip) · [12 GB and more](https://github.com/demetrius1313/VIPoolLimit/releases/download/v1.5/VIPoolLimit-1.5-12GB.zip)

## The problem

A fixed draw distance is a compromise in both directions. It is too long for a crowded district, where frames come late, and too short for an open road, where the card has time to spare. Card memory behaves the same way: once it runs out, data moves back and forth over the bus and the game stutters.

## How it works

The mod watches two things: the frame time and the card memory.

### Draw distance follows the frame time

Twice a second the mod works out the real average frame time from a counter the game updates every frame.

- Frames late for one second: the mod gives up one step or several. The later the frames, the more steps at once.
- Frames on time for ten seconds: the distance grows back in small steps, up to 100 %, the distance of the console. To grow past the distance VODKA had set, the card must also have memory to spare.
- If a step up made frames late, the next attempt waits longer, up to 160 seconds. This keeps the picture from pulsing.
- A single hitch does not restart the count, it only sets it back a little.
- Nothing changes in menus or while the world loads.

What is hardest to notice goes first:

| Steps | What changes |
|---|---|
| 0 | Everything as on the console |
| 1–6 | Detailed models give way to simple ones sooner (100 → 70 %), far cars lose small detail, the smallest far objects disappear. Large objects stay |
| 7–14 | The distance itself: 100 → 68 % |
| 15–20 | Distance 68 → 50 %, while detail nearby comes back a little |
| 21–22 | More small objects disappear |

The limit of the profile (`min`) can stop the mod earlier.

### Models out of view give way first

The game scores every model before loading it: about 1 to 2 when it is out of view, 6 to 8 when it is in view. When card memory runs short, the mod raises the score a model needs, so far models *behind the camera* are no longer kept. Models in view score well above the threshold and are not affected. When memory frees up, the threshold goes back.

VODKA has its own protection, which thins textures *in view*. The mod steps in earlier, so what you cannot see goes before what you can.

### What it changes

Seven numbers in the game's memory: the distance scale, the distance of detailed models, the distance of single props, the detail of cars, the small-object size and two loading thresholds. It does not change the game's code, the game's files or VODKA's files. At start it compares the game's code at every place it relies on. On a different build it does nothing.

## Which package to take

The DLL is the same in all three. Only the settings differ.

| Package | Shortest distance | Trims models out of view when less than this is left | Largest trim (props / detailed models) |
|---|---|---|---|
| `6GB` | 50 % | 150 MB | 50 / 60 |
| `8GB` | 60 % | 200 MB | 75 / 100 |
| `12GB` (and more) | 70 % | 300 MB | 100 / 200 |

## Install

1. Download the archive for your card (links at the top) and unpack it into the folder with `vodka.exe`, so that both files land in `mods`.
2. If you have an older `GtaPoolLimit.dll` in `mods`, delete it: that was the name of this mod up to 1.4.
3. Start VODKA as usual. Leave **Draw distance** in F10 alone: the mod controls it now.
4. After playing, look at `mods/VIPoolLimit.log`. It lists every change and its reason.

To remove the mod, delete `VIPoolLimit.dll`. To pause it while playing, set `auto = 0` under `[distance]` and `[offscreen]` in `VIPoolLimit.ini`; the file is read again every two seconds.

## Settings

| Setting | Meaning |
|---|---|
| `[card] gb` | Profile: 6, 8 or 12. 0 = by the memory of the card |
| `[distance] min`, `max` | Limits in percent. `min = 0` takes the limit of the profile |
| `[distance] detail` | 1 = adjust the level of detail too. 0 = only the distance and small objects, as in 1.5 |
| `[distance] fps` | Frame rate to hold, not counting generated frames. 0 = the cap set in VODKA |
| `[offscreen] prop_range`, `hd_range` | Fixed ranges, used when `auto = 0` |

If far objects appear too visibly, raise `min`. If the mod aims for the wrong frame rate, set `fps` yourself.

## What has been tested

Please read this before expecting a number.

- **Version 1.6** has only been tested against a fake game (see `tests`), not in the real one.
- **Version 1.5 in the game:** sixteen minutes on one PC, an RTX 3060 Laptop with 6 GB, Series S profile, DLSS Performance, cap 30, frame generation 2x. Median of real frames: 30.0 fps below 3500 draw calls, 29.0 at 3500 to 5000, 27.2 at 5000 to 6500. Memory stayed within the budget almost all the time. One fault was found: the distance fell to 50 % within 20 seconds and did not rise for the next 13 minutes, even when frames were on time for almost a minute. After that it returned to 55 % for only 7 seconds. The game clock 1.5 looked at counts no frame as shorter than the cap, so uneven frames seemed late to it. 1.6 measures the frame time differently.
- **How many frames the mod adds is not known.** That takes two runs of the same route, with the mod and without it, and nobody has done them yet.
- **Frame generation needs memory too**, roughly 250 MB on that card. On 6 GB it leaves little for the mod to work with.
- **The 8 GB and 12 GB profiles have not been tried on real cards.** Their limits are estimates. Logs from such cards are welcome in the issues.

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
