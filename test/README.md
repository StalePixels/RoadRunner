# Tests

They need the original at `original/ROADRUNN.TAP`. A test stops and names the variable that is missing.

On this computer, with a C compiler and Python 3:

| Test | What it checks |
|---|---|
| `rules/rules.py [SCENE ...] [--seeds N]` | `src/rules/` against the original, which runs in the small Spectrum of `rules/machine.c`. Both get the same keys and random numbers. All things, the state and the sounds must be equal at each pass, to the end of the scene. Also the scene after a run |
| `sound/sound.py` | `src/audio/player.c` against the original: every AY register at every tick, for the 3 tunes, each effect, and effects over each other |
| `../tools/map/check.py` | the map of the tape |
| `../tools/own.py check` and `../tools/masks.py check` | each picture against its mask |

On the Next, in [Pinesy](https://github.com/StalePixels/pinesy) or another MAME with Lua:

| Variable | What it is |
|---|---|
| `PINESY_HARNESS` | the folder of pinesy-harness |
| `PINESY_HARNESS_IMAGES` | a folder for the clones of the SD card |
| `BUILD_TYPE` | `debug` or `release`. It is `debug` when it is not set |
| `RR_HZ` | 60 for 60 Hz, for `next.sh` |

`play.py [--hz 60] [--jobs N] CHECK ...` runs these. A number after the name takes one scene, as `sprites:6`.

| Check | What it checks |
|---|---|
| `lockstep` | the rules as zsdcc compiles them, against the same rules on this computer, in each scene to its end |
| `sprites` | each scene to its end: attributes and pattern memory against the PNGs of `art/own`, frames with no new picture, and the length of a pass |
| `worst` | the same count of frames with the largest picture in all 14 places |
| `music` | what the first AY chip gets on the title page, against the original |
| `whole` | a game from the menu to the ending, and the title again |

`next.sh NAME SECONDS LUA [LINE ...]` is one run by hand. It starts the program on a clone of the SD card and runs the Lua code at each frame, or the function of a file, as `@pages.lua`. `next.lua` says what the code can use. The extra lines go in the scenario, such as `snap 20`. The log and the snapshots are in `build/test/next/NAME`. `pages.lua` walks through all the pages. `on.sh HOST FOLDER` copies what the tests need to another computer.

`SCENARIO=first` starts with the NEX alone on the card, so the program downloads the original. It needs the network. `SCENARIO=nowifi` is the same with no WiFi module.

`rules/z80/` is [superzazu/z80](https://github.com/superzazu/z80), with its licence.
