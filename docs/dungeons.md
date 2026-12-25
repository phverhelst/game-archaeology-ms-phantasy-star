# The first-person dungeons

The Master System has no 3D feature, and the game computes none. It plays a cartoon of 38 images, on which it places pieces of wall chosen from the floor map. Code addresses are those of the USA/Europe Rev 3 version.

## The principle

| Images | Role |
|---|---|
| 0 | standing still, clear corridor |
| 1 to 5 | one step forward; backwards, one step back |
| 6 | wall ahead |
| 7 to 13, 15 to 21, 23 to 29, 31 to 37 | quarter turns, 7 images each |
| 14, 22, 30 | copies of image 6 in the table |

A quarter turn exists in four variants, depending on whether there is a wall on the side being left and on the side coming into view. Turning right replays a left sequence backwards: 28 images serve all eight cases.

The corridor images (0 to 5) show an endless straight corridor. Routine `$6C46` looks up to ten cells ahead of the player and copies rectangles of tilemap taken from bank 6: opening on the left or right, back wall, door or stairs, at three depths. The first wall met stops the search.

## What it costs

| | Bytes |
|---|---|
| Packed tiles (22 sets) | 53,255 |
| Tilemaps (35) | 30,561 |
| Pieces of wall, doors, stairs | 15,232 |
| Maps of the 61 floors | 7,808 |
| **Total** | **106,856, or 20.4% of the cartridge** |

Without tiles or compression, the 35 distinct images would take 860,160 bytes, more than the whole cartridge (524,288).

Four savings add up:

- **Mirroring.** The turns are symmetrical: image 13 reuses the tiles of 7, 12 those of 8, and so on. Thirty-five distinct images need only 22 sets of tiles.
- **Three planes instead of four.** The fourth bitplane is not stored: routine `$6B8E` recomputes it as the OR of the other three. The backdrop therefore only uses colour 0 and colours 9 to 15.
- **The palette.** All dungeons share the same images. Only their colours change. Without light, the game loads palette 0.
- **Half a byte per cell.** A floor of 16 × 16 cells fits in 128 bytes.

## Speed

Measured by running the original code:

| | 60 Hz | 50 Hz |
|---|---|---|
| Decoding one image | 257,579 to 305,920 cycles | same |
| Pace | 6.1 frames per image on average, or 9.9 images per second | 5.3 frames, or 9.4 images per second |

A single frame lasts 59,736 cycles at 60 Hz: decoding takes more than four of them. To hide this, even and odd images go to two different areas of video memory (`$0000` and `$2000`), and the tilemap only switches once the image is ready.

## The floor map

| Value | Cell |
|---|---|
| 0 | passage |
| 1 | wall |
| 2, 3 | stairs to the next, previous floor number |
| 4, 5, 6 | door, locked door, magic door |
| 7 | false wall, crossed in two steps |
| 8 | passage with an object |
| 10 to 14 | like 2 to 6, but leading out of the floor |

In memory (`$CB00`), bit 7 marks an open door.

## Formats

**Image table** (`$705F`, 6 bytes): bank and address of the tiles, bank and address of the tilemap.

**Tiles**: blocks introduced by a control byte. `$00`: end. `$01`-`$7F`: one row of 3 bytes, repeated n times. `$81`-`$FF`: n rows of 3 bytes.

**Tilemap** (`$6B62`): low bytes, then high bytes, packed like one plane of the [pictures](pictures.md).

**Pieces** (`$6E8B`, 78 bytes per image, 26 per depth): back wall then door (destination, rows, width, source), size of the side openings, then for each side the destination and two sources, depending on whether the back is open or closed.

**Objects** (bank 3, 7 bytes): floor, cell, flag, type (0 item, 1 money, 2 battle, 3 scene), two content bytes.

## Observations

**Facing the wall is safe.** The encounter roll takes place after every move, turns included. It succeeds if a number from 0 to 255 is below 25. But the game cancels it if the cell ahead of the player is not a passage: facing a wall, there is no random encounter.

**Five unreachable battles.** Of the 186 objects in the table, five battles point at a cell that does not hold the value 8, which routine `$6963` requires. They can therefore never be triggered this way: a WERE BAT on floor 12 (the cell is a wall), three ZOMBIE and a WIGHT on floor 41, Fort Guaron B1. Abandoned content or typing error: the ROM does not settle the question.

## Checks

The Python decoder and the explorer's were compared with the original code, run in a Z80 core:

- 8,486 views, with identical video memory and tilemap: the 1,409 distinct situations met on the 61 floors, for each of the six corridor images, plus images 6 to 37;
- 61 identical palettes;
- 67,544 moves (explorer only): same images, same order, same final position.

Not compared: open doors and exits. In the explorer, a door opens without a key and without its animation.

The Japanese version contains the same dungeon data, with different code addresses.
