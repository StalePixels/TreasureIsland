# TreasureIsland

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
- `make` builds `build/debug/TreasureIsland.nex`. `make release` builds `build/release/TreasureIsland.nex`,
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

RAM from page 48 up is the game's. `src/game.h` has the plan. `gfx/pictures.json`
gives out the pages of the original and its pictures, 48 to 76.

## How the game works

| Path | What it is | Where |
|---|---|---|
| `src/main.c` | the start, the interrupt, the state | main memory |
| `src/splash/` | the Stale Pixels splash, the first thing that `main` calls | bank 21, `splash` |
| `src/sound.c` | the levels for the DAC, the notes of the AY chip, the copper's list | main memory |
| `src/rules/rules.c` | the rules of the dock, the ship and the island | bank 22, `view` |
| `src/view/flow.c` | the clock, the order of the scenes, what the rules call | bank 22 |
| `src/view/view.c` | rooms, sprites, the last page | bank 22 |

`game_run` in `src/view/flow.c` is the whole game. `docs/map.md` describes the original.

### Memory

After the start, MMU0 and MMU1 hold the original from 0xB148 to 0xF147, so `ORIG(address)` is a pointer to a byte of it. No ROM is mapped and no file can be read. MMU2 and MMU3 are the windows `SRC` and `WIN`. The interrupt saves both. `orig_byte` reads any byte of the original.

The game changes the original in RAM where the original did: the flags of the rooms and four blocks of the maps. The levels of the sounds take page 28, which the start-up needs, so nothing loads after `sound_make`.

The splash has bank 21 until `splash_show` returns. After it, the start-up writes its index in page 42, and page 43 gets the colours for the fades. So the splash runs once, before `boot_run`.

### Rules

- `src/rules/` changes the state and never draws. It has no hardware in it and compiles for a computer too. It tells the program what happened with the `on_` functions of `rules.h`.
- `cells` has the attributes of the original's screen. Things touch each other through them, so a thing is shown and hidden there with `show` and `hide`, in the original's order.
- A comment that starts with `Fault` marks a mistake of the original that is here on purpose.
- Run `test/rules/run.sh` after each change, and `test/next/lockstep.py` after a change of the compiler or its options. `play.lua`, `lockstep.lua` and `next.py` have the places in `game_t`. Change them together.

### Time

The original has no fixed rate. `spent` counts what a pass costs it, in T-states, with the `T_` values at the top of `rules.c`. `play` in `flow.c` gives the rules the time of each video frame, and what is over goes to the next one. So the speed is the same at 50 and 60 Hz. While a sound plays or a room is drawn, the original stands still for a time, and so does this game.

### Picture

Two screens of Layer 2, at pages 18 and 32. `view_room` draws a room on the hidden one: a tile of the ground, then the block over it. `gfx/own/ground.bin` has the ground, its plan for the whole island, and the digits. All of it is our own.

Everything that moves is a sprite. A thing has a slot with 4 sprites and 4 patterns of 8 bits. The upload after the interrupt sends the patterns of a slot when its figure has changed. `rows` cuts a figure from below, for a thing that goes into the ground. The first slot is in front.

The palette of the figures has the three cloaks of the dock 16 indexes apart, and the palette offset of the sprites takes them. The second palette of Layer 2 is the game's. The first is that of the loading screen.

The last page is the sea and a beach of the original's blocks, with a map of our own, `page_map`. `view_fade` scales both palettes from the copy in page 43.

`tools/art/all.sh` paints everything again and makes the tables, the palettes and the masks. `sheet.py rooms N ...` shows rooms and `sheet.py blocks` all blocks beside the original's, in `build/`.

In a PNG of a block, every ninth row is an attribute of the original. It stays black and white, so its mask is 0.

### Sound

`sound_make` works out the times of the original's loops and makes one level for each video line. The interrupt puts a frame of levels in the copper's list. The list has three instructions a line: a wait, the DAC, and one for the ship, where the sky and the sea go on in the border and the clouds scroll. The notes for the AY chip are in `src/sound.c`.
