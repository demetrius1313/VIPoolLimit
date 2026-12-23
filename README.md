# VIPoolLimit

A small mod for GTA VI 1.0.2.1 running under [VODKA](https://github.com/skuza-oss/vodka). It keeps the frame rate steadier by adjusting the draw distance and off-screen streaming while you play, instead of leaving them at one fixed setting.

[Описание на русском](README.ru.md)

**Early test version.** 1.5 has not been run in the real game yet, see [What has been tested](#what-has-been-tested).

**Download:** [6 GB](https://github.com/demetrius1313/VIPoolLimit/releases/download/v1.5/VIPoolLimit-1.5-6GB.zip) · [8 GB](https://github.com/demetrius1313/VIPoolLimit/releases/download/v1.5/VIPoolLimit-1.5-8GB.zip) · [12 GB and more](https://github.com/demetrius1313/VIPoolLimit/releases/download/v1.5/VIPoolLimit-1.5-12GB.zip)

## The problem

A fixed draw distance is a compromise in both directions. It is too long for a crowded district, where frames come late, and too short for an open road, where the card has time to spare. Card memory behaves the same way: once it runs out, data moves back and forth over the bus and the game stutters.

## How it works

The mod watches two things: the frame time and the card memory.

### Draw distance follows the frame time

Once a second the mod takes the average frame time from the game's own clock.

- Frames late for two seconds: small far objects go first, then the distance gets shorter. The later the frames, the bigger the step.
- Frames on time for ten seconds: the distance grows back in small steps, up to 100 %, the distance of the console. To grow past the distance VODKA had set, the card must also have memory to spare.
- If a step up made frames late, the next attempt waits longer, up to 160 seconds. This keeps the picture from pulsing.
- Nothing changes in menus or while the world loads.

### Models out of view give way first

The game scores every model before loading it: about 1 to 2 when it is out of view, 6 to 8 when it is in view. When card memory runs short, the mod raises the score a model needs, so far models *behind the camera* are no longer kept. Models in view score well above the threshold and are not affected. When memory frees up, the threshold goes back.

VODKA has its own protection, which thins textures *in view*. The mod steps in earlier, so what you cannot see goes before what you can.

### What it changes

Four numbers in the game's memory: the object distance scale, the small-object size and two loading thresholds. It does not change the game's code, the game's files or VODKA's files. At start it compares the game's code at every place it relies on. On a different build it does nothing.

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
| `[distance] fps` | Frame rate to hold, not counting generated frames. 0 = the cap set in VODKA |
| `[offscreen] prop_range`, `hd_range` | Fixed ranges, used when `auto = 0` |

If far objects appear too visibly, raise `min`. If the mod aims for the wrong frame rate, set `fps` yourself.

## What has been tested

Please read this before expecting a number.

- **In the game:** version 1.4 on one PC, an RTX 3060 Laptop with 6 GB, Series S profile, cap 30. It runs, follows the frame time and trims models out of view as described. **How many frames it adds is not known yet.** The sessions so far also differed in frame generation, DLSS mode and route, so they cannot be compared: in scenes of 6500 to 8000 draw calls the median was 29.2 fps without frame generation, and 24.2 with DLSS frame generation 2x and DLSS Balanced, where the card was 300 to 600 MB over its memory budget.
- **Frame generation needs memory too**, roughly 250 MB on that card. On 6 GB it leaves little for the mod to work with.
- **Version 1.5** adds the card profiles and has only been tested against a fake game (see `tests`), not in the real one.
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
