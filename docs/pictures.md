# The story pictures

Nine pictures of 160 × 96 pixels accompany the dialogue scenes. Code addresses are those of the USA/Europe Rev 3 version; the numbers can be recomputed with `tools/ps1gfx.py`.

## Result

| | Bytes |
|---|---|
| Nine full images, 4 bits per pixel | 69,120 |
| After reusing identical tiles | 31,616 |
| Packed tiles | 27,100 |
| Tilemaps and palettes | 4,464 |
| **Total in ROM** | **31,564, or 6.02% of the cartridge** |

Most of the saving comes from reusing tiles (54%), not from compression, which removes only 14.3% of the rest. A hypothesis, not measured: the dot patterns that simulate intermediate shades break the repetitions this compression needs.

## From code to image

Routine `$46D1` receives a picture number, 0 to 8, in `A`. It reads a 5-byte entry in the table at `$471E`:

| Bytes | Content |
|---|---|
| 0 | bank of the tiles |
| 1-2 | address of the palette, followed by the packed tiles |
| 3-4 | address of the tilemap, always in bank 24 |

It copies the palette, unpacks the tiles to video memory from `$2000` (tile 256, routine `$03FA`), then places the tilemap at row 3, column 6 of the screen (routine `$0390`).

In the Japanese version the table is at `$4979`. The nine pictures are identical there, with data and tilemaps at the same places in ROM.

## Formats

**Palette**: 16 bytes `%00BBGGRR`, i.e. 4 levels per component and 64 possible colours.

**Tiles**: 4 successive streams, one per bitplane. Each stream is a series of blocks introduced by a control byte.

| Control | What follows |
|---|---|
| `$00` | end of the plane |
| `$01`-`$7F` | one byte, to be repeated n times |
| `$81`-`$FF` | n literal bytes (n = control AND `$7F`) |

Once the planes are interleaved, a tile takes 32 bytes: 8 rows of 4 bytes, one per plane.

**Tilemap**: 20 × 12 words of 16 bits. Bits 0-8: tile number; bit 9: horizontal flip; bit 10: vertical flip.

## The pictures and their scenes

| No. | Picture | Scene |
|---|---|---|
| 0 | Nero struck down | opening |
| 1 | Nero dying | opening |
| 2 | Alis grieving | opening |
| 3 | Alis | meetings with Myau, Odin and Noah, ending |
| 4 | Myau | meeting, ending |
| 5 | Odin | meeting, ending |
| 6 | Noah | meeting, ending |
| 7 | Myau before his transformation | Laerma nuts |
| 8 | Winged Myau | Laerma nuts |

When Noah is met, the code chooses who speaks: Alis if she is alive, otherwise Odin, otherwise Myau (`$4461`).

## Checks

The highest tile requested by each tilemap is exactly the last tile decoded, for all nine pictures. The Python decoder and the explorer's give the same pixels.

The first tile of each picture (no. 256) is loaded but no tilemap uses it. Reason unknown.
