# The world map and encounters

Addresses: USA/Europe Rev 3 version. In the Japanese version the tables of bank 3 are at the same places; the table of map sheets is at `$0F4D`.

## Eleven map sheets

Each sheet measures 128 × 96 blocks of 16 × 16 pixels, or 2,048 × 1,536 pixels. All of them wrap around.

| Sheet | Content |
|---|---|
| 0, 1, 2 | Palma, Motavia, Dezoris |
| 3 | same data as Dezoris, without entrances; use undetermined |
| 4 | Camineet, Parolit, Palma spaceport |
| 5 | Gothic, Eppi, Loar, Abion, Bortevo |
| 6 | Drasgow, Scion |
| 7 | Paseo, its spaceport, Uzo, Casba, Sopia |
| 8 | entrances to the tunnels of Dezoris |
| 9 | Twintown, Skure |
| 10 | outside of the castle in the sky |

The town names do not appear in the tables. They were established from what the inhabitants of each town say.

## From block to pixel

The table at `$0DF1` gives 14 bytes per sheet: address and bank of the map, six animation settings, bank of the blocks, address of the palette, address of the entrances.

A map is divided into 8 × 8 screens of 16 × 12 blocks. Each row holds nine pointers, the ninth repeating the first to close the world; a ninth row does the same vertically. A screen already used is not stored twice: sheet 8 holds only 3 different screens for 64 displayed.

A screen is packed like one half of a dungeon tilemap: `$01`-`$7F` repeats a byte, `$81`-`$FF` announces literal bytes, `$00` ends. The game keeps four screens in memory (`$CC00`-`$CFFF`), around the player.

A block points to four tiles: 8 bytes, at `$8000 + 8 × number` in the bank of the blocks.

## Block attributes

One byte per block at ROM `$FC6F`, 256 for the planets, then 256 for the towns.

| Bits | Meaning |
|---|---|
| 0 | blocks walking, the LandRover and the ice digger |
| 1 or 3 | blocks the hovercraft; all dry land carries bit 1 |
| 2 | event: lava, gas, sand trap… |
| 3 | entrance: town, dungeon, building, character |
| 4 to 7 | battle backdrop |

On Dezoris, the ice digger destroys blocks `$D8` to `$DF`.

## Entrances

Six bytes: row, column, type, three parameters. The row is coded as screen then line (`$B` at most). Type 8: another map; 10: dungeon; 12: building, character or scene. An entrance covers 2 × 2 blocks.

## Encounters

On foot, each step draws a number from 0 to 255; an encounter occurs if it is below 16, i.e. one chance in sixteen (`$5F63`). In a vehicle the threshold is divided by four. The 192 zones of the three planets all share the same value, although the format allowed it to vary.

The group of monsters depends on two things:

```
zone    = screen of 16 × 12 blocks where the player is    ROM $C000, 2 bytes, 64 per planet
terrain = kind of block under the player's feet           ROM $C5A0
group   = list[terrain][zone]                             ROM $C470, 16 per terrain
monster = group[random from 0 to 7]                       ROM $C180, 8 bytes per group
```

Palma uses terrains 0 to 9, Motavia and Dezoris the following ones. Two neighbouring cells, one on the plain and the other in a forest, can therefore hide very different monsters, and the difficulty also changes on crossing an invisible screen border.

In dungeons the group is fixed per floor (ROM `$F619`, second byte), with a threshold of 25 in 256 on floors that have encounters. The roll takes place on every step, but also on every quarter turn: turning on the spot is not without risk. If the cell ahead of the party is blocked, the game gives up the battle (`$0F3C`).

Blocks `$C3` to `$C6` on Motavia are traps: on foot, they always trigger a battle against an ANT LION.

Seven monsters appear in no encounter table and no reachable fixed battle: ROBOTCOP, TARZIMAL, SHADOW, GD.DRAGN, LASSIC, DARKFALZ, SACCUBUS. They are started by scenes.

## Checks

`tests/map_reference.c` places the player on each of the 36,864 blocks of the three planets, using the game's own teleport routine, and asks the original code for the block, its attributes and the eight possible monsters. The explorer gives the same answers everywhere. The 704 screens of the eleven sheets are also identical.

Not checked: animated colours (sea, lava), shown here in their initial state. Vehicles have their own page: [characters and vehicles](characters.md).
