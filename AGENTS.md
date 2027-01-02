# TurboEsprit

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
- `make` builds `build/debug/TurboEsprit.nex`. `make release` builds `build/release/TurboEsprit.nex`,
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
- `sp.py say "TEXT"` changes English into the symbols that the framework's
  `speech` folder speaks (`docs/speech.md`).
- `sp.py add --iso3d` adds the isometric engine and a small start for it
  (`docs/iso3d.md`).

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
- `gfx/own/` is for data that `own_load` reads. `make` adds every file there to the NEX and writes
  their numbers in `src/disk/own.h`. This game has no such files: its own data is `data/own.bin`,
  which the `Makefile` adds, with its numbers in `src/own.h`. Keep it out of `gfx/own/`, or it is in
  the NEX twice.
- `spooge.py lib add` of SPO/OGE adds library functions: the original's memory, `own_load`,
  file calls without the ROM, and the original's time. SPO/OGE's `docs/library.md` describes
  them, and the tools `dis.py`, `z80.h` and `leaks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h`, `src/disk/regions.h` or `src/disk/own.h`:
`make` writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How the game works

`docs/map.md` describes the original. The rules follow it to the last bit, with its faults. `test/rules/run.py` runs them beside the original's own code.

| Folder | Bank | What |
|---|---|---|
| `src/` | main memory | `main.c`: loading, the order of pages, races and lives, keys, the interrupt |
| `src/rules/` | 16, 22, main | the pass. The cars and walkers are in bank 22 (`src/streets/streets.lst`), the state, the board and what both banks use in main memory |
| `src/view/` | 17 | the picture of the street |
| `src/front/` | 18 | the pages of text, the dashboard, the map, the line of messages, the colours of the city, and the menu before the game |
| `src/noise/` | 19 | tunes, effects and engine, called by the interrupt |
| `src/boot/machine.c` | page 40 | sets the layers and their palettes, once, after the data is loaded |
| `src/splash/` | 21 | the Stale Pixels splash, a copy of StalePixels/splash. It runs first, and only once |

### Our own data

`tools/art/` draws everything: houses, cars, people, dashboard, letters, colours. `tools/art/make.sh` runs it and writes `data/own.bin`, which the Makefile appends to the NEX, and the headers `src/own.h`, `src/view/space.h`, `src/view/sprites.h` and `src/view/pages.inc`. The game reads that data from its own NEX at the start. After a change in `tools/art/`, run `make.sh`: `make` does not.

The loading screen is a mask over the original's: `tools/art/loading.py` paints it, then `tools/masks.py make`.

No dither, and hard edges only.

### Pages

`src/game.h` has them all. The program needs 2 MB.

| Pages | What |
|---|---|
| 18-27, 48-57, 210-219 | the three pictures of Layer 2: one shows, one waits for the next frame, one is drawn |
| 58-62 | the original from 0x6000 on, each byte at its own place in a page |
| 63, 46 | the tables of the rules, and the board. In the rules' banks they are in slots 2 and 3 |
| 39 | the sprites of the next picture |
| 11 | letters, the tilemap and the buffer for files |
| 42, 43 | bank 21: the splash until `splash_show` returns. Then 42 is the index of the pictures, which `boot_run` loads, and 43 a page of the dashboard, which `load` reads. Each load fills its page to the last byte |
| from 64 | our own data: `src/own.h`. 200 has the themes |
| 201, 202 | the texts of the menu before the game: `PAGE_README` and `PAGE_GUIDE` |

### The menu before the game

`start_run` in `src/front/start.c` shows it once, after `load` and before the interrupt starts. It is `start_menu` of SPO/OGE, with `text_reader` and `text_screen`, which need interrupts off, the ROM in slots 0 and 1, and page `boot`. They write in page 11 and in the palette of the text. `machine_set` comes after them and sets both for the game.

- README is `README.TXT` in the folder of the NEX. Instructions is `TurboEsprit.txt`, the second original file in `game.cfg`, with `optional = yes`: with no WiFi the game starts without it. A text with a length of 0 has no item.
- City colours writes to `theme`. Its names and samples are in `PAGE_THEMES`, which is in slot 2 while the menu shows.
- The cheats are `cheat_lives`, `cheat_fuel`, `cheat_cool` and `cheat_safe` in `src/rules/state.c`. With all of them 0 the rules are equal to the original. A cheat never leaves out a `roll()`, so the dice stay the same.
- `cheat_lives` does not count a life that ends with `ALERT_CRASH`, in a game and in practice. `KEY_QUIT` still takes one: it is the only way out of a race that does not end.
- With `cheat_cool` the heat stops at 9. A fault in the engine still comes.

### Time

A pass is a fifth of a second. `main.c` counts how much of a pass has gone by, and the picture shows the things on their way from the last pass to this one. So the game does not depend on how long a picture takes.

A display of 60 Hz shows 16 rows less than one of 50 Hz. `up` is then 7: Layer 2, the text and the sprites all go up by so many rows, so that the line of messages stays in view.

### The picture

The street is 320 x 136 pixels of Layer 2 in columns. The scale falls with the distance as the original's does: `tools/art/space.py`.

- **Walls.** Each column of the screen has a kind of house, a place in its front and a scale. `street.c` works that out for each column, and leaves out a column that has not changed in that buffer. `street.asm` draws one as runs of a colour with PUSH BC, from ready lists.
- **Ground.** Each row has a type: street, junction, stop line, crossing. A row is copied only when its type changes. The lines and slabs move by colours, 64 of them, that the interrupt sends.
- **Things.** Hardware sprites with 4 bits a pixel. There is a picture for each size. The patterns go up by DMA when they are not there yet, and `tiles_out` cuts at the edges of the view and behind corners.

### Themes

`theme` in main memory is the colour theme, 0 to `THEMES` - 1. `city_colours` in `src/front/city.c` applies it when a race starts. The menu before the game sets it. Theme 0, Vivid, is the cities as `tools/art/colours.py` has them.

- A theme changes the fronts of the houses (64 to 183 of the Layer 2 palette) and the distant towers (14, 15), for each of the four cities. Sky, road, pavement, dashboard, map, sprites and text are the same in all themes. The fronts far away are blended with the haze of the city.
- `tools/art/themes.py` has the colours. `python3 tools/art/look.py --themes FOLDER` makes a picture of each theme with the four cities.
- `PAGE_THEMES` has the data. Map it to a slot to read it. At `THEME_NAMES` each name has `THEME_NAME` bytes and ends with a 0. `THEME_LIST` has the addresses of the names with the page in slot 2. At `THEME_SWATCHES` each theme has `THEME_SWATCH` colours, 2 bytes each: two walls, trim, glass. `src/own.h` has the numbers.

### Rules for a change

- No text, number table or shape of the original in a source file. Take it from the loaded data by its address.
- **A variable in a bank starts at 0.** The compiler drops any other first value of a variable that is not `const`, without a warning. In main memory a first value works.
- Check sound by the recorded sound, not by what goes to the registers.
- The interrupt handler uses slots 6 and 7 and puts them back.
- Bank 17 and main memory are nearly full. In a debug build they are fuller than in a release.
- `sp.py audit` names uses of other banks in `main.c`, in `tick`, `rule`, `streets` and the calls of `front`: they run while that bank is mapped, or give the address to `sp_far16`. The uses in `src/rules/game.c` are in the part for the host. Any other line is a fault.

### Different from the original

- The two pages about copies of the tape do not show.
- A menu before the game has two texts, cheats and the colours of the city.
- A car that is stuck across the road comes free after three seconds of keys: `car_free` in `src/rules/car.c`. `main.c` calls it after the pass, so `race_pass` stays equal to the original.
- 0 in the menu chooses another city. The original needs a new load for that.
- The things move between two passes.
- Each city has its own time of day.
- The ordinary cars have several shapes and colours.
- The engine makes a sound, and the tunes have two chips.
- The map shows more of the city.
- The tables go to the SD card.
