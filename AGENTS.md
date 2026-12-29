# RoboCop 2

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
- `make` builds `build/debug/RoboCop2.nex`. `make release` builds `build/release/RoboCop2.nex`,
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

## How this game works

`docs/map.md` is the map of the original: where everything is on the disk, and the rules. The engine is built from it. Correct the map first when a rule is wrong, then the code.

| Part | Where | What it does |
|---|---|---|
| `src/main.c` | main memory | the course of a game, the loop of a platform stage, the keys, the frame interrupt |
| `src/state.c`, `src/view_state.c`, `src/shared.c` | main memory | all state, and what more than one bank calls |
| `src/rules/` | bank 16 | the rules of the three platform stages. State only, no drawing |
| `src/view/` | bank 17 | how a platform stage looks. It never changes the state |
| `src/front/`, `src/games/` | bank 18 | every other screen. `src/games/` has the rules of the puzzle and the range |
| `src/audio/` | page 31 | tunes and effects |

### Pages

| Pages | What |
|---|---|
| 18 to 23 | Layer 2: the world, or the screen of bank `front` |
| 24 | in play at 0x4000: the map of the stage and the original's tables (`STAGE_*` in `src/game.h`) |
| 25 | the font and small pictures of the panel |
| 48 to 63 | the original's eight banks, as `tools/map/orig.py` gives them |
| 64 to 104 | finished pictures (`gfx/pictures.json`) |
| 108 to 113 | Layer 2: the panel in 112 and 113. The range keeps its street in 108 to 111 |
| 114 on | sprite tiles with 4 bits a pixel |
| 216 to 221 | Layer 2: the second screen of the range |

So the game needs 2 MB.

### Time

A pass of the original takes 3 frames of 1/50 s in a platform stage and in the range, and 2 in the puzzle. The rules run once a pass. The view draws a picture for each frame, at a place between the last two passes. `part` says where, from 0 to 17. At 60 Hz a frame counts 5 of 18 in place of 6.

### Picture

- The world is a ring of 16 x 12 tiles on Layer 2. The hardware scrolls it, and `world_draw` draws only tiles that come into view or change.
- The copper changes the bank, the scroll and the clip window at line 127 for the panel, and back at line 192.
- In the platform stages everything that moves is a sprite. Pattern RAM is a cache of 122 tiles, and the last 5 places are the borders and the energy bar.
- The screens of bank `front` start with `panel_screen`, and `panel_values` keeps the panel up to date. The range draws on two screens in turn (`draw_page`), and takes the street from a third.
- On Layer 2 an index is its own colour, RRRGGGBB. Sprites have a palette of their own: groups 0 to 2 for the panel's sprites, 3 to 15 for the set `men`.

### Rules for a change

- Keep the order of work in `rules_pass`. The original's results depend on it.
- State that another bank or a test reads is in `src/state.c`. A constant table that a bank indexes goes there too: z80asm warns `integer range` for arrays in a bank.
- After a change of a rule, run the tests that compare with the original: `test/README.md`.
- The painters are in `tools/art/`. After one has run, make the masks again: `tools/masks.py make GROUP`.
- `tools/map/items.py` writes `map.json`, and `tools/map/tables.py` writes `gfx/pictures.json` from it.
