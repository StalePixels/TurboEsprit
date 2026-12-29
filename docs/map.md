# Map of the original

The original is `Turbo Esprit - Side 1.tzx`, the tape for a 48K ZX Spectrum. This page says where everything in it is and how the game works. `tools/map/map.json` has each item with its place in the file, and `tools/map/check.py` decodes them all.

Addresses are those of the running game. A word has its low byte first. Distances along the road are in cells, and distances across it in lanes, each of eight eighths.

## The tape

A BASIC loader and a small machine code loader come first, at the normal speed of the ROM. The loader then reads three blocks. The first two are faster than the ROM's, and none of them is scrambled.

| Block | Place in the file | In memory | What it is |
|---|---|---|---|
| te1 | `2015:7168` | 0x4000 | the loading screen, and a table of mirrored bytes at 0x5B00 |
| te2 | `9242:37305` | 0x686B | the game |
| te3 | `46578:1100` | 0xFA1E | the end of the game. It covers the end of te2 |

The game starts at 0xFD11. `tools/map/orig.py` gives the memory, with the place in the file of each byte.

Side 2 of the tape has the same bytes in another container.

## A pass

One turn of the main loop, a pass (0x7300), has no pacing. It takes about a fifth of a second. All rates below are for one pass.

In this order:

1. The player's car (0xEAE2): pedals, steering, turns, the gun, what it runs into.
2. The hit car next to it (0xF6E3).
3. The gang on its way through the city (0xDDF4).
4. The road moves on. At its end the next block is made (0x7BBE).
5. The map (0xE0FF), or the colours (0x876F) and the things in view (0x881F). The things that burn count their passes there, so only those in view do. The pedals (0xE96A) work after that.
6. The key of the map (0xE0AA). The picture goes to the screen (0x862E).
7. The walkers (0x8F23), then the other cars (0xAB47).
8. The pass counter at 0x75F8. The traffic lights (0x8EE2). The line of messages (0xBAB8). Heat and fuel (0x93D5).

## Numbers

- **0x9560** is the seed of the city: `seed = seed * 1509 + 41`. It gives the ways into the city, the meeting place and the hiding places.
- The R register gives the other dice, at 0x93E0, 0x9096, 0x9193, 0xB170, 0xE990, 0xF62C and 0xF71B.

## The board

The road ahead is at 0x5C00-0x63FF. The high byte of an address is the lane, 0x5C to 0x63, and the low byte the place along the road, with the far end at the low side. 58 cells are in view. The middle of the road is between the lanes 0x5F and 0x60.

The two side roads of the junction are at 0xFD60 and 0xFEBB, 12 cells for each row. The cell next to the road is at 0xFD6B + 12 * row on the left and at 0xFEB0 + 12 * row on the right.

A cell has the number of the thing that is there. A thing is longer than one cell and can be between two lanes:

| Value | What |
|---|---|
| 0 | nothing |
| 1-3 | walkers |
| 4-11 | things that stand: posts, signs, pumps, road works |
| 12 | the player's car |
| 13-27 | the other cars |
| 0xC0 and up | the mouth of a side road, in the outer lane: bit 5 is the side, bits 0-4 the row |
| 0xFD, 0xFE | a car that reaches in from the lane beside it |
| 0xFF | the rest of a car's length |

## The things

0x7702 has 12 bytes for each number:

| Byte | What |
|---|---|
| 0 | eighths of a lane to the side |
| 1 | flags: 80 it is there, 40 on a side road, 20 in the right half, 08 steers right, 04 changes lanes, 02 burns, 01 stands |
| 2 | kind: 01 a car, 02 a special one, 04 one of the gang. The top two bits count the fire |
| 3 | colour |
| 4 | picture |
| 5 | direction: 0 away from us, 1 to the right, 2 towards us, 3 to the left. In a turn 4 and 8 more |
| 6, 7 | its cell |
| 8, 9 | on a side road: cells from the corner, and the row |
| 10 | what it plans at the junction: 80 a turn, 40 to the right, 20 it has to stop, 10 across the other lane |
| 11 | speed |

## The city

Each city has 339 bytes, the four one after the other from 0x686B. 0xFDBB says which is where. The game copies one to 0x9282.

- 256 bytes for the 32 x 32 junctions: one byte has four junctions, one above the other. A set bit says that there is no road: bits 0-3 to the north, bits 4-7 to the east.
- 32 bytes for the streets from south to north, and 32 for those from west to east. The low bits are the lanes each way. Bit 7 is a street of one way and bit 2 says which.
- Two bytes with the streets that leave the city, then eight pairs with the places where the gang hides.

A block goes from one junction to the next. The place of the block gives its houses, so a street looks the same each time: `road.c` has the sums of 0x9564-0x9854. A junction gets its shape from the ways that are closed there and from the kinds of its two streets (0x9854, 0x98D4). The shape says who gives way and if there are lights.

Where a narrow street meets a road of two lanes each way, one side of it is closed, and the other has a garage.

The lights go through the steps at 0x8F10. Each has its time and the directions that have to stop.

## The player's car

0xEAB5 has three bytes for each gear: how fast the revs grow, their upper and lower limits, and how much speed they give. The gears change by themselves. Slow at a standstill gives reverse.

A turn of the wheel moves the car by one or two eighths. A turn with the fire key makes the car turn at the next corner. Off a corner it turns round. The faster the car, the longer its tyres slide. While the keys are down the turn goes on, so the car can stop across the road. At a corner, a post or a garage it can then be stuck for good.

After a turn that ends at a junction, the original marks a lane change on the wrong record: that of the last car of the gang that it looked at (0xDA80), not the player's.

Every 64 passes the revs go off the tank of 40 units, and there are 11 tanks. The heat goes up and down there by the dice. Once in a while the seed makes a fault in the engine: then the heat only goes up, and at 11 the engine stops for good. A garage fills the tank and ends the fault. The car has to stand on the side road with its arrows off.

## The gun

It hits the first thing in front of the car, up to 20 cells away and only near the middle of the car. By the dice, half of the hits on a car count.

| Hit | |
|---|---|
| a walker | 100 penalty |
| a car | 300 penalty |
| the hit car | 500 points |
| a car with drugs after its delivery | 500 points |
| a car with drugs before that | 50 points, and the gang is warned |
| the armoured car | nothing |

The numbers in memory are a tenth of these. For a car that has to stop already they are penalties.

To run into a fast car of the gang, or into the hit car, gives 50 points each time, and takes one from its armour. Without armour it stops and gives up, which counts more than its wreck.

## The gang

0x785E has ten bytes for each of its three cars: flags and heading, the junction behind it, the junction ahead, the way between them (up to 0x5E), what it does, its speed, and where it hides.

1. The armoured car with the money comes in by one of the four roads and goes round the meeting place, which is a junction near the middle.
2. The cars with the drugs come in one after the other, 64 times 8 passes apart. Each goes to the meeting place, waits there for the armoured car, and then goes to its hiding place.
3. After four deliveries the armoured car leaves the city.
4. When a car of the gang is shot before a delivery, all the others know. They go home.

A car finds its way by a search up to five junctions deep (0xE165). It keeps away from the junction where the player is.

While one is on the board it is an ordinary car of the traffic with other colours.

## End of a life

A crash, an empty tank, an engine that has seized, or the quit key ends a life. There are four. The game is also over when all three cars of the gang are caught, hidden or away.

Practice has one life, the lowest skill and no gang.

## The picture

0x78C2 has 12 bytes for each of the 58 cells in view: the row of the screen, the sizes, 32 units in pixels at byte 6, and the places of the lanes.

The walls are drawn as edges, and then filled. Doors and windows are not drawn: a wall has one colour.

0xC581 has eight bytes for each picture: the place of its smallest size, then the lengths to the next six. At that place there are three forms, by the top bits of the first byte.

| First byte | What follows |
|---|---|
| 0 in bits 6 and 7 | a picture |
| 0x40 | a word and lengths: one place for each angle from which the player sees it |
| 0x80 | a word: the place of a picture that is to be shown the other way round |

A picture:

| Byte | What |
|---|---|
| 0 | bits 0-3 the width in bytes. 0x10 its rows have gaps. 0x20 it has lights |
| 1 | how far its middle is from its left side |
| 2 | the height |
| 3 on | the pixels, the bottom row first |
| then | the edges for each row: bits 0-2 the pixels to leave free at the left, bits 3-7 the width of what is behind it. In a picture with gaps the count is in pairs, and bit 7 says that another pair follows |
| then | for one with lights four lists, by side and by direction: a count, then pairs of a value and a place |

The last four pictures are fires. They have no edges and two sizes.

## The texts

0xA98F has the words of all texts. The last letter of each has its top bit set. In a text, a byte from 0x81 on is a word, by its number.

A page of text is a stream: how many letters follow, then the letters. 0xFF and two bytes is a place in pixels, 0xFE and one byte a step to the right. 0x8F and a colour in front clear the screen. A page ends at a 0.

A message has its place, how many letters it has, and the letters. 0 is the name of a car or a direction that the game puts in, and 0xC0 and up a number.

The dashboard and the map are made of patterns of 8 x 8 pixels at 0xAA2F, by streams of commands (0xA4D6).

## The tunes

There are two tunes of two voices for the menu and the tables, and one of one voice before each life. 0xFA13 has the starts of the four voices.

A voice is a stream. A byte under 0x80 says how many notes follow. In a note, the high half is its length, from 0xE6B0, and the low half its pitch, 0 for a rest. The rest are commands:

| Byte | What |
|---|---|
| 0x80 | the end |
| 0x81, 0x82 | sets the key, or adds to it |
| 0x83, 0x84 | sets the tempo, or adds to it |
| 0x85, 0x86, 0x87 | jump, call and return |
| 0x88 | one voice or two. Two voices take turns on the beeper, one interrupt each, so the tempo is halved |
| 0x89 | goes back a number of times |

0xE6C0 has the half period of the lowest octave, in units of four T-states, with 16 added for the loop. The next octave has half of it.

## Controls

0x7524 has the keys, which the menu can change. At the start they are J, L, K, A, S, M and T: left, right, fire, slow, fast, map and quit.

The menu saves the tables to tape and loads them.
