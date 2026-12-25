# Items

ROM addresses, USA/Europe Rev 3 version. The explorer's Items tab reads all of this from the ROM, except the effects and the gifts made in scenes, which were described by hand from the code.

## Where the data is

| Data | Address | Format |
|---|---|---|
| Names | `$7DA3` | 8 characters per item |
| Properties | `$7FAB` | one byte per item |
| Attack or defence bonus | `$183A` | one byte per item |
| Shops | `$F70D` | 10 bytes: last article, then three times number and price |
| Resale price | `$F82F` | two bytes per item; 0: refused |
| Dungeon contents | `$EF5C` | 7 bytes per cell |
| Item dropped by a monster | monster record, byte 24 | number |

The property byte: bits 0 and 1, slot (weapon, armour, shield); bit 2, cannot be dropped; bits 4 to 7, can be used by Alis, Myau, Odin, Noah.

## Findings

- **The equipment comes down to 32 items**: 15 weapons, 9 suits of armour and 8 shields. The name table holds 64 in all; the names that follow are vehicles, usable items and story items. What comes after the table is no longer text: nothing is hidden behind it.
- **Two items have no source**: `M SYSTEM` (no. `$3D`) and `ZILLION` (no. `$3F`). No shop, chest, monster or scene gives them, and using them does nothing. The Japanese name of the first is explicit: 「マスターシステム」, Master System. The second is Sega's light gun. Two nods to the brand, never wired in.
- **The roadpass hides behind a fake article.** The second-hand shop in Scion sells "secrets" for 200 mesetas. The shopkeeper counts the requests in `$C2EC`: he refuses twice without taking the money, then hands over the roadpass (`$2C46`).
- **Three items are only found by searching.** The flute in Gothic, the mirror shield on the islet of Motavia, the hovercraft in Bortevo. The first two are tested cell by cell (`$2839`), and only if their existence was learned beforehand.
- **The wand is an unlimited escape** in battle (`$2299`), whereas the Escaper disappears when used. It fails against the same monsters.
- **The guns' bonus is useless** for a plain attack: their damage is fixed. See [battles](battles.md).

## Limits

The sources come from a search through the tables and the scene code. The effects were read in the code, not compared by execution.
