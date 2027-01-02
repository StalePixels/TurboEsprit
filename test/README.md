# Tests

| Test | What it does |
|---|---|
| `../tools/map/check.py` | decodes every item of the map, and checks that every byte of the tape file is in one |
| `rules/run.py [SEED ...]` | runs the rules beside the original's own code in a Z80 core, and compares the whole state after each pass, and the car and the street in the messages |
| `sound/run.py` | records the menu tune on an emulated Next, and looks for each note in the sound |

Each ends with 0 when all is right, and prints what is not. They need the original in `original/`. The first needs Pillow, the last numpy.

`next/look.sh NAME SECONDS PROBE` is one run on an emulated Next, started from NextZXOS, with a Lua probe.

| Variable | What it is |
|---|---|
| `TE_ROM` | for `rules/run.py`: a file with the 16K ROM of the 48K Spectrum |
| `TE_HARNESS` | the folder of pinesy-harness |
| `PINESY_HARNESS_IMAGES` | a folder for the SD card images, outside the project |
| `TE_BUILD` | `release`, or `debug` |
| `TE_HZ` | 60 for a display of 60 Hz |
| `TE_TAPE` | `no`: the original is not on the card |
| `TE_NET` | `yes`: with the network, at real speed. A test of the download needs it |

| Probe | What it does |
|---|---|
| `next/play.lua` | presses keys, reads variables and takes pictures at given times. Its head has the variables for them |
| `next/costs.lua` | measures the parts of a picture in frames of the display |
| `sound/ay.lua` | writes down the notes that go to the first sound chip |

After a change, run the tests of what changed.
