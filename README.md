# Phantasy Star (Master System): a study of the ROM

How Phantasy Star (Sega, 1987) fits in 512 KB, and a way to explore its resources and mechanics.

**This repository contains no ROM and no resource extracted from the game.** The tools and the explorer read your own copy.

## The explorer

**[Open it online](https://phverhelst.github.io/game-archaeology-ms-phantasy-star/explorer/)**, or open `explorer/index.html` from a copy of this repository, and choose your Phantasy Star ROM (`.sms`, or a `.zip` containing it). It is a single self-contained page: the ROM is read locally and sent nowhere. The USA/Europe and Japanese versions can be loaded together.

You can walk through the 61 dungeon floors and the three planets, simulate battles, play the 182 scenes, listen to the music on both sound chips, and read or run 449 named routines.

| Version | CRC32 | SHA-1 |
|---|---|---|
| USA, Europe (Rev 3) | `00BEF1D7` | `07fcf297be4f4c9d92cd3f119a7ac48467e06838` |
| Japan | `6605D36A` | `c9a40ddd217c58dddcd6b5c0fe66c3a50d3e68e4` |

A file named "Rev A" also circulates: it is Rev 3, byte for byte.

## The studies

| Subject | Status |
|---|---|
| [Architecture](docs/architecture.md) | how the program is built; read this first |
| [Story pictures](docs/pictures.md) | decoded, checked on both versions |
| [First-person dungeons](docs/dungeons.md) | walkable, compared with the original code |
| [Battles](docs/battles.md) | bestiary and simulator, compared with the original code |
| [World map and encounters](docs/map.md) | planets, towns and monster groups, compared with the original code |
| [Characters and vehicles](docs/characters.md) | images and movement; passability rules compared with the original code |
| [Items](docs/items.md) | prices, users, effects and sources of the 64 items |
| [Magic](docs/magic.md) | 18 spells, most of them compared with the original code |
| [Dialogue](docs/dialogue.md) | English and Japanese texts compared with the original code; scenes can be played |
| [Sound](docs/sound.md) | driver described; 20 tunes and 53 sound effects, PSG and FM |
| [Routines](docs/routines.md) | 449 routines named and described |

Each page says what was checked by running the original code, what was only read, and what is inference.

## Command line tools

Python 3, standard library only:

```
python3 tools/ps1gfx.py rom.sms                # measures the pictures
python3 tools/ps1gfx.py rom.sms -o extracted   # also writes PNGs
python3 tools/ps1dungeon.py rom.sms            # dungeons
python3 tools/ps1code.py rom.sms               # inventory of the code
python3 tools/ps1code.py rom.sms 05B1          # code of one routine
```

## Checking against the game

The programs in `tests/*.c` run the ROM's original code in a Z80 core, [superzazu/z80](https://github.com/superzazu/z80) (MIT, to be fetched separately), and record what it produces:

```
gcc -O2 -I ../z80 tests/dungeon_reference.c ../z80/z80.c -o dungeon_reference
./dungeon_reference rom.sms views > reference.txt
python3 tools/ps1dungeon.py rom.sms --check reference.txt
```

The programs in `tests/*.js` drive the explorer itself. They need Node, Playwright and Chrome:

```
node tests/dialogue.js rom.sms    # every text and every scene
node tests/magic.js rom.sms       # spells
node tests/movement.js rom.sms    # walking, vehicles, random battles
node tests/timing.js rom.sms      # time spent in each mode, at 60 and 50 Hz
```

The catalogue of routines lives in `code/*.tsv`; `python3 tools/build.py` copies it into the page.

## Credits

Phantasy Star is a work of SEGA, which holds the rights to it. This is a personal, non-commercial study, not affiliated with or endorsed by SEGA. Names and trademarks belong to their owners.

This study leaned on earlier work, consulted but not copied:

- the disassembly by lory90 (2019), read through the mirror [sung3r/ps1disasm](https://github.com/sung3r/ps1disasm);
- the disassembly of the Japanese version by Maxim, [maxim-zhao/psrp](https://github.com/maxim-zhao/psrp), also the source for identifying the tunes.

Included in the page: [emu2413](https://github.com/digital-sound-antiques/emu2413) by Mitsutaka Okazaki, MIT licence, compiled to WebAssembly by `tools/fm/build.sh`.

Code and documentation were written with the help of Claude (Anthropic), under the direction of Philippe Verhelst.

## Licence

Code: [MIT](LICENSE). Documentation (`README.md`, `docs/`) and catalogue (`code/`): [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Neither covers the game.
