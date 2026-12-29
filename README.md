# Road Runner

Road Runner for the ZX Spectrum Next, with 256-colour scenes, hardware sprites and a full frame rate. It is an enhancer, made with [SPO/OGE](https://github.com/StalePixels/SPOOGE): it plays your own copy of the ZX Spectrum game of 1991. The scenes, the enemies, the texts, the music and the effects come from that file, and without it the program stops at its start-up screen.

<img src="docs/screenshots/title.png" width="256" height="192" alt="The loading screen: the Road Runner's head in front of orange rings, over the name of the game"> <img src="docs/screenshots/room.png" width="256" height="192" alt="The desert with a sign for free bird seed: the Road Runner jumps beside a falling bomb, and the Coyote flies over him"> <img src="docs/screenshots/run.png" width="256" height="192" alt="The road at a bridge: the Road Runner jumps over a barrier, with the Coyote behind him">

## Get the game

The game is on SPUN, the Next's package manager: [Road Runner Enhancer](https://spun.nextbestnetwork.com/catalogue/c5lowg). On a Next with SPUN:

```
.spun get c5lowg
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/c5lowg/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/road_runner](https://www.stalepixels.com/dev/spooge/road_runner/).

## What you need

- A ZX Spectrum Next with 1 MB or more.
- `RoadRunner.nex`.
- The original tape file, `ROADRUNN.TAP`, 50312 bytes. Put it in the folder of the NEX. When it is not there, the program downloads it over WiFi.

Open `RoadRunner.nex` in the NextZXOS Browser.

## The game

You are the Road Runner, and there are 8 scenes. In scenes 1, 3, 5 and 7 you are on one screen: eat the good seed, take the icons, and stay away from everything else until the time is over. In scenes 2, 4, 6 and 8 you run, with Wile E. Coyote behind you: jump over what is on the road. PW is your energy. With less of it the Coyote comes nearer, and with none you lose a life.

| Key | What it does |
|---|---|
| O, P | left, right |
| Q | jump |
| A | duck |
| SPACE | peck |
| F | stop, until fire |

The menu at the start has your own keys, a Kempston joystick, and the Sinclair keys 6 to 0.

## Build

You need Docker, git and Python 3.9 or later.

```
git submodule update --init
make release
```

This writes `build/release/RoadRunner.nex`. The build does not need the original. The tools and the tests do, in `original/`.

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): the original's data and rules.
- [test/README.md](test/README.md): the tests.

The original game belongs to its owners. Nothing of it is in this repository or in the NEX.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
