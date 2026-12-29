# RoboCop 2

An enhancer for the Spectrum game RoboCop 2 (Ocean, 1990), for the ZX Spectrum Next. It is a new engine that plays the levels, texts, tunes and sounds of your own copy of the game, with new colours. It is made with [SPO/OGE](https://github.com/StalePixels/SPOOGE).

What is new:

- 256-colour tiles, sprites, scenes and loading screen
- smooth scrolling and movement, 50 or 60 pictures a second
- the music keeps all three voices while an effect plays

The game itself is the same: the same stages, rules, speed and scores.

<img src="docs/screenshots/scene.png" width="256" height="192" alt="RoboCop and a police officer beside a patrol car, above the panel with the time and the score"> <img src="docs/screenshots/river-rouge.png" width="256" height="192" alt="RoboCop between two gunmen in the River Rouge sludge plant"> <img src="docs/screenshots/civic-centrum.png" width="256" height="192" alt="RoboCop and two gunmen in the Civic Centrum">

## Get the game

The game is on SPUN, the Next's package manager: [RoboCop 2 Enhancer](https://spun.nextbestnetwork.com/catalogue/1jc0dx). On a Next with SPUN:

```
.spun get 1jc0dx
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/1jc0dx/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/robocop_2](https://www.stalepixels.com/dev/spooge/robocop_2/).

## What you need

- a ZX Spectrum Next with 2 MB of RAM
- the original disk image, `Robocop 2.dsk`, 225536 bytes, CRC32 `D3298F36`

Put `RoboCop2.nex` and the disk image in one folder on the SD card, and start the NEX. Without the image, the program downloads it over WiFi. Any other version of the game is refused.

You must own the original, or be allowed to use it.

## Controls

Press 1 to 4 in the menu to start with one of these:

| Key | Controls |
|---|---|
| 1 | keyboard: Q up, A down, O left, P right, M fire |
| 2 | Sinclair joystick 1 |
| 3 | cursor keys, 0 to fire |
| 4 | Kempston joystick |

Press 5 to choose your own keys for 1, and 6 to see the scores. R pauses the game, and any key goes on.

In the platform stages:

- Up jumps. With left or right it jumps to that side.
- Up while fire is down aims up.
- Fire next to a weak wall, a crate or a man punches. Elsewhere it shoots.
- Down and fire at a door goes through it.
- Up or down on a lift rides it, after its switch is on. Shoot the switches.
- A hostage walks to you when you are near. Touch them for an arrest. Do not shoot them.

In the memory puzzle, each press moves one cell, and cells burn behind you. Hold fire and press a direction to turn that row or column. Reach all goals of the round before the time is over, and keep off the traps.

In the shooting range, hit the enemies and not the civilians. With a rating below 50% your shots do less in the later stages.

## Different from the disk version

The loader of the original disk damages the code that gives you the T, H and S weapons, so they do nothing there. Here they work.

## Build

You need Docker, git, GNU make and Python 3.9 or later.

```
git submodule update --init
make release
```

The result is `build/release/RoboCop2.nex`. The build does not need the original. The tools for the pictures do, in `original/`.

- [docs/map.md](docs/map.md): the map of the original disk, and the rules of the game
- [AGENTS.md](AGENTS.md): how the engine works
- [gfx/README.md](gfx/README.md): pictures and masks

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
