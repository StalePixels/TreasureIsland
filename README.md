# Treasure Island

Treasure Island, by Mr. Micro for Sinclair Research, on the ZX Spectrum Next. This is an engine of its own that plays your copy of the Spectrum game, with 256-colour pictures, hardware sprites and a new picture in every frame. The rooms, the pirates and the rules are those of the original. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

You are Jim Hawkins. Get past the men on the dock, cross the ship, and find the treasure in the 64 rooms of the island.

<img src="docs/screenshots/pirate.png" width="256" height="192" alt="Jim throws a cutlass at a pirate on the north shore of the island"> <img src="docs/screenshots/ship.png" width="320" height="256" alt="Jim jumps across the ship, over the rats and under the arms of sleeping pirates"> <img src="docs/screenshots/key.png" width="256" height="192" alt="Jim beside the key, with a pirate behind the palms">

## Get the game

The game is on SPUN, the Next's package manager: [Treasure Island Enhancer](https://spun.nextbestnetwork.com/catalogue/vkkn30). On a Next with SPUN:

```
.spun get vkkn30
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/vkkn30/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/treasure_island](https://www.stalepixels.com/dev/spooge/treasure_island/).

## Play

You need a ZX Spectrum Next with 1 MB or more, and `TreasureIsland.nex`.

1. Copy `TreasureIsland.nex` to a folder on the SD card.
2. Start it from the NextZXOS Browser. A key ends the Stale Pixels splash early.

The program needs the original tape, `Treasure Island (Sinclair).tzx`, 42444 bytes. When it is not in the same folder, the program downloads it over WiFi.

| Keys | |
|---|---|
| Q or 9 | up |
| A or 8 | down |
| O or 6 | left |
| P or 7 | right |
| M or 0 | start, jump on the ship, throw the cutlass on the island |
| H | pause |
| T | go on after a pause |
| T and B together | quit |

A joystick in Sinclair mode sends 6, 7, 8, 9 and 0.

## Hints

- On the ship, jump over the rats, and only when the arm above is up.
- Take a cutlass before you go near a pirate. He throws his own when you are in line with him.
- There is a key, and it opens something. When you have the treasure, take it to the ship.
- After a death you go back to the room before.
- The score at the end is a per cent number. Pirates, things and the treasure all count.

## Build

You need git, GNU make, Python 3.9 or later, and Docker.

```
git submodule update --init
make release
```

The NEX is `build/release/TreasureIsland.nex`. The build does not need the tape.

Nothing of the original is in this repository or in the NEX. The original belongs to its owners.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
