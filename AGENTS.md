# Road Runner

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/RoadRunner.nex`. `make release` builds `build/release/RoadRunner.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## The game

Road Runner, an enhancer of the ZX Spectrum game of 1991. [docs/map.md](docs/map.md) has the data and the rules of the original. The engine is made from the map, and not from the original's code.

| Path | What |
|---|---|
| `src/main.c` | the start-up, the interrupt, keys, and the calls for sound |
| `src/screen.c` | drawing on Layer 2 and the tilemap, for any bank |
| `src/game.h` | pages, tiles and the calls that all parts share |
| `src/setup/` | bank 16: loads everything once |
| `src/play/play.c` | bank 12: a game, and the loop of a scene |
| `src/play/view.c` | bank 12: the things as sprites, and the scroll |
| `src/play/pages.c` | bank 12: menu, title, the pages between the scenes, the scene after a run |
| `src/rules/` | bank 12: the rules. They change the state and never the screen |
| `src/audio/` | page 31: tunes and effects, in the interrupt |
| `tools/map/` | the map of the tape, and its check |
| `tools/own.py`, `tools/art/` | the pictures: painting, masks, and the data for the NEX |
| `test/` | [test/README.md](test/README.md) |

### Pages

| Pages | What |
|---|---|
| 11 | the map of the tilemap, at 0x6000 |
| 14 | its tiles |
| 18 to 23 | Layer 2, one buffer |
| 24, 25 | bank `play` |
| 28, 29, 40 to 42 | SPO/OGE |
| 31 | page `audio`, with the data of the tunes and effects |
| 32, 33 | bank `setup` |
| 48 to 52 | the original from 0x5B00 on |
| 53, 54 | the panel and the portraits |
| 55 | the original's bank 3. Free after the start |
| 56 to 59 | sprite patterns, 64 in a page |
| 60 to 67 | the two rooms |
| 68 to 83 | the two runs |
| 84, 85 | the gorge |
| 86, 87 | the view of the fall, and the Coyote in it |

Everything is in RAM after the start, so nothing loads later. The program fits in 1 MB.

### Pictures

`gfx/pictures.json` has the panel and the portraits. The sprites have rows that go left and right in turn, and the scenes are made of tiles, so the table cannot describe them. They have their own masks in `gfx/own/`: the finished index XOR all bits set where the original has a set bit. `tools/art/blob.py` joins the masks, `make` adds them to the NEX before the data of SPO/OGE, and `src/setup/setup.c` makes the same plain form from the player's file and puts the masks over it.

- `tools/own.py paint` paints them again from `original/`, with the colours of `tools/art/colours.py`. `tools/art/screens.py` paints the panel and the loading screen, and then `tools/masks.py make` makes their masks.
- A scene is painted whole, and stored in strips of 16 pixels. A run repeats after 31 strips.
- A sprite has 4 bits for each pixel, and a slice of the palette. Index 3 is transparent.
- After a change of `PLAY` in `colours.py`, run `tools/own.py paint`, `tools/art/screens.py`, `tools/masks.py palette play art/panel/middle.png` and `tools/masks.py make`. `gfx/own/play.nxp` and `gfx/palettes/play.nxp` must be the same.

### Time

The rules run once for each pass: 3 frames of 1/50 s in a room, 3.12 in a run. `play.c` counts in 1/256 of a frame, with longer passes at 60 Hz. In each frame the view shows the things between their last place and the new one, and the scroll in the same way. An animation by x or y follows the place that is shown.

### Screen

- The tilemap is on top: texts, the numbers of the panel, and black columns at the edges of a run. Then the sprites, then Layer 2. The ULA is off.
- The copper sets the scroll of Layer 2 at line 0 and sets it back to 0 below the play area. A new strip is drawn where the edges hide it.
- Pattern memory is a cache of 128 places. `view_show` sends the new patterns and all attributes after the frame interrupt.

### Slots

`src/screen.c` and the loader use slots 0 to 3 and put them back. The rules and the view read the original's tables at 0x4000 to 0x7FFF: `rules_map` puts them there, and `rules_unmap` brings the tilemap back. Text can be printed only after `rules_unmap`. The interrupt uses slot 6 and puts it back.

### Sound

The tunes go to the first AY chip and the effects to the second. Only the interrupt writes to them. The game asks with `music_play`, `music_quiet`, `sound_ask` and `fx_hush`.

### Rules for a change

- After a change in `src/rules/`, run `test/rules/rules.py`. After one in `src/audio/player.c`, run `test/sound/sound.py`.
- Keep the faults that `docs/map.md` lists.
- Read a table of the player's file, and do not copy it into the source.
