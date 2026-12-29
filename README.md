# Turbo Esprit

The 1986 driving game by Durell for the ZX Spectrum, enhanced for the ZX Spectrum Next with [SPO/OGE](https://github.com/StalePixels/SPOOGE): the same four cities, traffic and gang, in 256 colours, with 20 to 25 pictures a second at top speed and 50 when it is quiet.

You drive a Lotus through a city and look for a gang. A car with money meets the cars with the drugs, and you stop them. Everybody else on the road drives by the rules, and so should you.

The program has nothing of the original in it. It reads the cities, the rules' numbers, the texts and the music from your own copy of the tape.

<img src="docs/screenshots/1-dusk.png" width="320" height="256" alt="Dusk: the yellow Lotus and a van at a zebra crossing, between houses with lit windows"> <img src="docs/screenshots/2-night.png" width="320" height="256" alt="Night in the city: traffic at a zebra crossing"> <img src="docs/screenshots/3-day.png" width="320" height="256" alt="By day: the Lotus behind two cars in a street of shops">

## Get the game

The game is on SPUN, the Next's package manager: [Turbo Esprit Enhancer](https://spun.nextbestnetwork.com/catalogue/6j4rue). On a Next with SPUN:

```
.spun get 6j4rue
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/6j4rue/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/turbo_esprit](https://www.stalepixels.com/dev/spooge/turbo_esprit/).

## What you need

- A ZX Spectrum Next with 2 MB.
- `Turbo Esprit - Side 1.tzx`, the tape, 47679 bytes. Put it in the folder of the NEX on the SD card. Without it, a Next with WiFi downloads it at the first start.

Start `TurboEsprit.nex` from the browser.

## Play

Choose a city with 1 to 4, then PLAY with 8, or PRACTICE with 7. Practice has no gang.

| Key | |
|---|---|
| S | faster |
| A | slower, and backwards from a standstill |
| J, L | left, right |
| K | fire |
| K with J or L | turn at the next corner. Away from a corner, turn round |
| M | the map, and back to the street |
| T | end this life |

On the map, J, L, A and S move it. The race goes on, but your car gets no gas. The menu changes all seven keys, and a Kempston joystick works when you choose its directions there.

- The line under the dashboard says where a car of the gang was seen: N and E are the streets of the map. They have other colours than the traffic, and the car with the money is armoured.
- Shoot a car with drugs after it has met the money, or run into it until it stops. That gives the most points. If you do it before the meeting, the others are warned and go home.
- The hit car comes for you. If it stays next to you, it wins.
- A person that you hit, an ordinary car that you shoot: these go on your penalty. At the end you are in one table or in the other.
- Watch the fuel and the temperature. A garage is where a small street is closed on one side: stop there with the arrows off.

Start a turn when the car is in the junction, not before it, and let go of the keys when the car is round. Too early or too long, and it stops across the road. If it is stuck there, keep a key down: after some three seconds it stands straight in a free lane.

There is no pause, as in the original.

The menu saves the tables on the SD card, in `TurboEsprit.sco`.

## Build

You need Docker, git, make and Python 3.9 or later. After a clone, `git submodule update --init`.

```
make release    build/release/TurboEsprit.nex
make            build/debug/TurboEsprit.nex
```

The build does not need the original. The tools and the tests do: put it in `original/`, which git ignores.

[docs/map.md](docs/map.md) describes the original, and [AGENTS.md](AGENTS.md) how this program works.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).

`test/rules/z80.c` is a Z80 core for the tests, Copyright (c) 2019 Nicolas Allemand, under the MIT licence in its folder. It is not in the program.
