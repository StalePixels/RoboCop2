# Tests

They need the original in `original/`. A test names a variable of the shell that is missing.

| Variable | What |
|---|---|
| `RC2_ROMS` | a folder with MAME's ROM set `specpls3`, to run the original |
| `RC2_HARNESS` | the folder of pinesy-harness, which starts NextZXOS from a copy of an SD card image |
| `PINESY` | the emulator for the original, when it is not in its usual place |
| `RC2_BUILD` | `debug` or `release`, which is the default |

All runs are without sound.

## The original against our rules, on this computer

`test/original.sh OUT SECONDS` runs the original with the script in `RC2_STATE` and writes a log. `RC2_KEYS` presses keys, `RC2_STAGE` chooses the stage, and `RC2_SEED` plays with random keys.

| Script | Program | What it compares |
|---|---|---|
| `test/state.lua` | `test/rules/pass.c` | each pass of a platform stage: the player, enemies, shots, map, energy, score, time. `RC2_CASE=1` brings rare things |
| `test/games/state.lua` | `test/games/games.c` | each pass of the puzzle and of the range |
| `test/front/state.lua` | `test/front/compare.py` | the message screens. `RC2_AT` is the address of a routine of the original, and each new picture of the screen becomes a file. The program compares one with a snapshot of the Next, black against not black |
| `test/sound/state.lua` | `test/sound/sound.c` | the registers of the sound chip in each step. `RC2_TUNE` chooses a tune, `RC2_EFFECTS=1` plays all effects |

Compile the programs with `-fpack-struct=1 -DRULES_TEST`, with the sources that they name.

## The program on the Next

| Test | What it checks |
|---|---|
| `test/next/boot.py` | the start-up: the loading screen and the menu, pixel by pixel. With `--download`: the file comes from the server first, at real speed |
| `test/next/missing.scn`, run with the harness | no original and no WiFi: a snapshot of the message |
| `test/next/play.py` | play of the first stage, with the state each half second and snapshots |
| `test/next/play.py` with `RC2_SCN=whole.scn` | the whole game, from the menu to the ending |
| `test/next/play.py` with `RC2_SCN=front.scn` and `RC2_M` | one message screen, with snapshots for `test/front/compare.py` |
| `test/next/play.py` with `RC2_SCN=games.scn` and `RC2_STAGE` | the passes of the puzzle and of the range in each second, and snapshots |
| `test/next/play.py` with `RC2_SCN=speed.scn` and `RC2_STAGE` | the speed in the fullest scene: frames for each picture, and lines for each part |
| `test/next/play.py` with `RC2_SCN=chips.scn`, then `test/sound/chips.c` | what the program writes to the sound chips in the menu, before a stage and in play |
| `test/replay/replay.py STAGE SEED` | the compiled rules: it records the state before and after each pass on the Next, and runs the same pass on this computer |

## Nothing of the original

`test/original_bytes.py` looks for bytes and texts of the original in the release NEX and in every file that git would take.
