# The original

Treasure Island, by Mr. Micro, published by Sinclair Research in 1984, for a 48K Spectrum. The file is `Treasure Island (Sinclair).tzx`, 42444 bytes, CRC32 D61CA0C4. `tools/map/map.json` has the place of every item, and `tools/map/check.py` decodes them to `build/map/items/`.

## The tape

Five standard blocks, in plain bytes.

| Place | What it is |
|---|---|
| `70:115` | the loader in BASIC. It loads the next block and calls 0xB743 |
| `216:6912` | the loading screen |
| `7128:58` | code: copies the screen, loads the last block to 0x7148, copies 80 bytes from 0xE358 to 0xFE69, and jumps to 0x716A |
| `7193:35250` | the game, 0x7148 to 0xFAF9 |

A place in the file is the address less 0x7148, plus 7193.

`check.py` names the bytes with no item. Those at 0x7174, 0xB570, 0xDF0A, 0xE19C and 0xE3A8 are 0. Those at 0x79CA, 0x7FBC and 0xC830 are left over from the author's work, and nothing uses them.

## Pictures

**Blocks.** 0x7F70 + 144n, for n from 1 to 95. A block is 32 x 32 pixels: four columns of four cells, column by column. A cell is 8 bytes of pixels and its attribute. 91 to 95 are empty.

**Rooms.** 0xB5D3 + 48n: six rows of eight blocks. 1 is the title, 3 the dock, 4 the ship, 5 to 68 the island. 0 and 2 are not used. The island has eight rows of eight rooms. Room 5 is the lower left one, and the number goes up to the right and then upwards.

**Figures.** 24 x 24 pixels, 3 bytes a row, 72 bytes each, drawn with XOR. Four pictures in a row have the figure 0, 2, 4 and 6 pixels to the right. The number of the picture is ((x AND 7) + 1) / 2, and the figure goes to the cell of x.

| Address | What it is |
|---|---|
| 0x79CD | Jim: four pictures each for left, right, up and down |
| 0xC83A | the same with a cutlass |
| 0xC3B0 | the set that shows: a copy of one of the two |
| 0xCCC4 | Silver, in the same order |
| 0xD14E, 0xD4B8 | the two pirates who guard a room, four pictures that follow in time |
| 0xD82C | a cutlass in the air: left, right, up, down |
| 0xDCCA | the men on the dock: left, right |
| 0xDF14 | the arm of a pirate on the ship, four pictures in time. The first is up |
| 0xE034 | cheese, bones, barrel, spade, key |
| 0xE4BE | a cutlass on the ground, 20 rows, dark on light |

Up and down have x at a multiple of 8. After a death Jim can have x at 2 with a picture for up or down, and then he shows the next one.

0x71CA has the letters of the last page, 256 x 64 pixels, with rows in the order of the Spectrum's screen.

## Things

A thing has 10 bytes: x, y, bytes from one picture to the next, speed, width in bytes, height, address of the picture, attribute, and bit 7 for "it is there". y counts up, and the top line is 0xC0 - y.

A thing gives its attribute to the 3 x 4 cells under it, and 7 when it goes away. All that touches is found in the attributes, never in the pixels. A cell of value 7 is free. A cell with bit 6 is a thing. All others are walls. The fourth row of cells counts too, also when the figure does not reach it. With y at 0x18 that row is below the screen, in the memory after the attributes.

| Attribute | The thing |
|---|---|
| 0x07 | Jim |
| 0x05 | the cutlass that Jim throws |
| 0x41 | Silver |
| 0x42 | barrel, spade |
| 0x43, 0x44 | the pirates |
| 0x45 | the cutlass that a pirate throws |
| 0x46 | cheese, key |
| 0x47 | bones |
| 0x68 | a cutlass on the ground |

## Controls

| | Keys |
|---|---|
| up, down, left, right | Q A O P, or 9 8 6 7 |
| fire | M or 0 |
| pause | H. T ends it |
| quit | T and B together |

The game looks at them in this order, and takes the first one that is down. The numbers are those of a Sinclair joystick.

## The order of the game

1. The title: room 1. Fire starts.
2. The dock. Lives 3, score 0.
3. The ship. At its end, each life that is left is a point.
4. The island. Lives 3 again.
5. The last page, with the score as a per cent number. It has two digits, 99 at the most, and stays for about 8 seconds. Then the title comes again.

The game is over when the last life is gone, when the player quits, or when the treasure is on the ship. In the last case the colours run through 63 values, and the game waits for fire. The texts at 0xF6E8 and 0xF737 never show: the code that prints them is switched off.

### The dock

Jim starts at 0x78, 0x20. Left and right are 2 pixels for each pass, up and down 1. x stays from 4 to 0xE6, y from 0x20.

Three men walk at 0xE4, 0x9B, at 0x28, 0x5A and at 0x78, 0x3C. Each moves 2 to the side in a pass, and 1 up or down in every third pass. At x below 3 or from 0xE6 on, he turns, and both directions change. When he touches Jim, Jim dies and starts again. The scene ends at y 0x9E and more with x from 0xB7 to 0xC2.

### The ship

Jim starts at 8, 0x39. He walks left and right by 2, and jumps with fire. A jump goes 23 passes, with the changes of y at 0xE8CB, and 2 to a side when the key for it is down at the start.

On the ground he dies with x from 0x1C to 0x3B, 0x5C to 0x7B, 0x9A to 0xBB, and from 0xD8 on. In a jump he dies under an arm that is not up: with x from 0x20 to 0x33, 0x60 to 0x73 and 0xA0 to 0xB3. The arms take their next picture in every 18th pass. The scene ends when he jumps to x 0xEC.

The clouds, the top 32 lines, go 1 pixel to the left in each pass.

### The island

Each room has a byte at 0xEC63, which the start of a game copies to 0xEC23.

| Bits | |
|---|---|
| 7 | a pirate is here |
| 6 | he is the first of the two, in green |
| 5 | he has a cutlass |
| 0 to 2 | the thing: 1 cheese, 2 bones, 3 barrel, 4 spade, 5 key, 6 cutlass |

The places are at 0xEB23 and 0xEB63 for the pirates, x and y, and at 0xEBA3 and 0xEBE3 for the things. A pirate stands still. Two things have x at 0x74, so they show the picture two further on: a cheese looks like a barrel there.

**A pass**, in this order:

1. The pirates take their next picture in every 25th pass.
2. Jim walks 2 pixels, or throws.
3. A pirate throws.
4. The pirate's cutlass flies.
5. Silver.
6. A delay of about 20000 T-states. Jim's cutlass flies.
7. Any cell of Jim that is not 7 or 5 kills him.
8. The shed and the ship.

**The edges.** x at 0 leads to the room at the left, with x 0xEE. x from 0xEF leads to the right, with x 2. y from 0xC0 leads up, with y 0x18. y below 0x19 leads down, with y 0xC0. The game tests y also when Jim walks to the side, so one step to the side at the upper or lower edge takes him back.

**A death.** Jim goes back to the place where he came into the room before, and has no cutlass. When something else came onto him (step 7), he still looks as if he had one.

**Points.** Cheese, key and bones 2, barrel and spade 1, a cutlass 0, a pirate 1, the treasure 5, the ship 5.

**Jim's cutlass.** He takes one from the ground. He throws it the way he looks. It flies 2 pixels in a pass for at most 39 passes and is then gone.

**The pirate's cutlass.** He throws once in each visit, when Jim's y is from 7 below his to 8 above, and x is less than 0x48 to the right or up to 0x40 to the left. It flies as long as Jim's does, then lies on the ground. There Jim can take it, and the pirate has none in later visits.

**The treasure.** The key in room 48 opens the shed in room 61: block 22 at 0xC169 becomes 23. In room 61, with x from 0x78 and y below 0x60, Jim then takes the treasure. The block becomes 2, and so do the two blocks at 0xBB5E between the island and the ship. In room 29, with x below 0x86, the game is won.

**Silver.** When Jim has the treasure, Silver comes after 50 passes in a room, to the place where Jim came in.

### Faults

- Silver never shows when he comes. The game draws another thing in his place, most often Jim. Nobody sees or feels Silver until the room is drawn again, when Jim takes something.
- The routine at 0xF51E, with which Silver follows Jim, is never called.
- When Jim's cutlass hits a thing or a pirate, the search goes on for 255 bytes in the pixels of the screen, from the line under the cutlass. A byte of 0x43 or 0x44 there counts as a pirate. So one hit can give two points, and a hit on a thing can kill the pirate in the room.
- On the ship, a pause that ends while the border is black ends the scene.

## Time

No interrupt paces a scene. The time of a pass is what its code takes, in T-states of 3.5 MHz.

| | |
|---|---|
| a pass on the dock | 1000 |
| a pass on the ship | 42200, and all times there are double: the interrupt colours the border and takes half of each frame |
| a pass on the island | 22960 |
| to draw or remove a thing | 7900 |
| to look at the cells under a thing | 1800 |
| to draw a room | 440000 |
| the wipe before the dock and the ship | 2700000 |

When Jim walks on the island, a pass takes about 40500, so there are 86 in a second.

## Sound

Loops that switch the speaker. Nothing else moves meanwhile.

| When | What | T-states |
|---|---|---|
| something is taken | 256 half waves of 38 + 13e, for e from 256 down to 1 | 436100 |
| the key | the same, twice | 872200 |
| the treasure | 10 times 256 half waves, for e from 1 up to 256 | 4327700 |
| a death | 24 steps, for n from 24 down to 1. In each, a counter goes from 26 + 256n to 0, 37 T-states a turn. Bit 4 of its two bytes together is the speaker | 3058400 |

In a death the thing also loses one line in each step and goes one line down. There is no tune.
