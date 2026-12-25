# The routines

The code of Phantasy Star fits in 29,561 bytes, or 5.6% of the cartridge: 14,132 instructions, in banks 0 and 1 and at the start of bank 12. The rest is data.

The explorer's Code tab disassembles the chosen ROM and adds this repository's catalogue to it. No listing is published here.

## The catalogue

`code/routines.tsv` gives each routine an address, a name, an area, a state and a role. A routine is an address called by `CALL` or `RST`, or reached through a jump table. The trace (`tools/ps1code.py`) finds 449 of them, plus 174 scripts for inhabitants and scenes (182 numbers). The names are ours.

| State | Meaning | Count |
|---|---|---|
| V | behaviour rewritten and compared with the original code | 62 |
| R | role read in the code, without comparison | 385 |
| ? | role uncertain | 2 |

| Area | Useful entry points |
|---|---|
| Core | main loop `$00AF`, interrupt `$0103`, waiting for a frame `$0052` |
| Display | interrupt jobs `$018F`, tiles `$03FA`, tilemaps `$6B62`, dungeons `$6B8E` |
| Sprites | `$576A` animates and composes, `$588B` sends |
| Palette | fades `$7B05` to `$7B92`, flashes `$7BAC` |
| Math | random `$05B1`, multiplications `$0429` and `$044C`, division `$04FE` |
| Sound | [sound](sound.md) |
| Text | dialogue `$31CF`, letter `$33D6`, dictionary words `$333E` |
| Windows | unroll `$3A57`, save the backdrop `$3AA6` |
| Battle, dungeon, map | [battles](battles.md), [dungeons](dungeons.md), [map](map.md) |

## The Japanese version

`code/addresses_jp.tsv` links 447 routines to their Japanese address; `code/routines_jp.tsv` describes the 19 routines specific to that version, mostly the FM chip and the welcome screen. The Code tab therefore works with both ROMs. The "checked" states apply to the USA/Europe version.

## Three examples

**Randomness (`$05B1`).** A 16-bit shift register: a few rotations and XORs produce one bit, which enters from the right. Starting from `$733C`, the sequence repeats after 63,457 draws. The number returned is mixed with the processor's R register, which counts instructions. R does not alter the seed: it only scrambles the result.

**Waiting (`$0052`).** The main program leaves a job number in `$C208`, then waits. The end-of-frame interrupt runs that job (colours, sprites, tilemap, controller…) and puts back zero. The whole game moves at this pace, and video memory is mostly written during that short moment.

**Text (`$33D6`).** Each letter is made of two tiles and followed by one frame of waiting: this is what sets the speed of the dialogue. Codes from `$80` stand for a whole word in a 128-entry dictionary.

## Converting or improving a routine

The catalogue gives what is needed to replace a routine: its callers, those it calls, the registers it receives. The "Run this routine" section counts its cycles and shows the memory it changes. A rewritten version can be compared with the original by the method used in this repository's tests.

## Checks

`tests/cpu_reference.c` compares the Z80 written in JavaScript with superzazu's core: 2,080 runs of 52 routines, with random registers and memory, or 35 million instructions. Registers, flags, cycles, work RAM and video memory are identical. The Z80's two undocumented flags are not compared.

Multiply8 (65,536 cases), Multiply16 and Divide (200,000 cases each) give the results of ordinary arithmetic. Random follows the formula described over 200,000 draws.

Not checked: the 385 roles marked "read". The content of the inhabitants' scripts is read from the ROM by the explorer: see [dialogue](dialogue.md).
