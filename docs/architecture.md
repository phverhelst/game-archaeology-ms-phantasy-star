# The architecture of the game

How a program of 29,561 bytes brings a 512 KB role-playing game to life. This page shows how the pieces described elsewhere fit together. Addresses are those of the USA/Europe Rev 3 version.

Each choice is placed in one of two categories: **idea**, a way of organising things that would hold on another machine; **machine**, an answer to a constraint of the Master System.

## Overview

```mermaid
flowchart TD
  subgraph P[Main program]
    B["Main loop $00AF"] -->|"mode $C202"| M["20 modes, table $00BE"]
    M --> R["Rules: battle, items, magic, scenes"]
    R --> E["Game state in RAM"]
    R --> A["WaitFrame $0052"]
  end
  A -->|"job number $C208"| I
  subgraph I[Interrupt, every frame]
    T["Job table $018F"] --> V["Video processor"]
    T --> J["Controller"]
    T --> S["Sound driver, bank 12"]
  end
  I -->|"$C208 back to 0"| A
  D["Data: 29 banks"] -->|"one at a time, at $8000"| R
```

Two programs share the processor. The first decides, the second shows. They only communicate through memory: a job number, a sound request (`$C004`), a prepared tilemap (`$D000`), a sprite list (`$C900`).

## 1. The main loop: a state machine

*Idea.* The loop reads the mode in `$C202`, calls the matching routine from the table at `$00BE` and starts again. Nothing else.

| Mode | Prepare | Run |
|---|---|---|
| Startup | 0, 1 | |
| Title | 2 | 3 |
| Spaceship journey | 4 | 5 |
| Nothing | 6, 7 | |
| Map | 8 | 9 |
| Dungeon | 10 | 11 |
| Scene, dialogue or battle | 12 | 13 |
| Moving walkway | 14 | 15 |
| Entering a name | 16 | 17 |
| Picture frame, never requested according to the trace | 18, 19 | |

The even number loads images and music, then adds 1 to the mode: the loop moves on by itself to the odd number. Changing place amounts to writing a number: 8 for the map, 10 for a dungeon, 12 for a scene.

Battle is not a mode: it is a routine, `$100F`, that is called and returns. From the map it goes through mode 13, like a conversation. In dungeons, mode 11 calls it directly, and so do some scenes. Hence the same menus and windows everywhere.

## 2. Time: one frame, one job

*Idea.* The video processor interrupts the program every frame. The game makes this its only clock:

1. it prepares its result in RAM;
2. it writes a job number to `$C208`;
3. it waits until that number goes back to zero (`$0052`).

The interrupt (`$0103`) picks the job in the table at `$018F`:

| Job | Sends |
|---|---|
| 0 to 6 | nothing: only the sound moves on |
| 8 | sprites, cursor, controller |
| 10 | sprites, including the monster's animation |
| 12 | a dungeon tilemap, 1,536 bytes |
| 14 | sprites, heroes, water and lava, map edge coming into view |
| 16, 18 | palette and screen, 24 or 28 rows |
| 20 | turns the screen on |
| 22 | palette, fades and flashes |

**If the game is late, nothing breaks.** The number is still zero, so job 0 runs: the picture does not change, but the music keeps its tempo.

**Pause costs almost nothing.** The button triggers a separate interrupt (`$0066`), which flips `$C212`, in modes 5, 9, 11 and 13 only. The frame interrupt then only mutes the sound, without putting `$C208` back to zero: a program waiting for that zero stays stopped. The modes also test `$C212` at the start of each turn, and wait in `$00F1`.

**There is no delay in seconds.** Everything is counted in frames, which has a consequence in Europe: see below.

## 3. State: records at fixed places

*Idea* for the records, *machine* for the fixed addresses. The 8 KB of RAM are entirely laid out in advance; nothing is allocated during play.

| Area | Content |
|---|---|
| `$C000` | sound driver, one 32-byte record per channel |
| `$C200` | mode, controller, job, palettes, battle in progress |
| `$C300` | place: position, planet, floor, vehicle |
| `$C400` | 4 heroes, then 8 monsters, 16 bytes each |
| `$C4C0` | inventory, money, party size |
| `$C500` | adventure flags |
| `$C600` | chests opened and dungeon encounters already met |
| `$C800` | sprite records, 32 bytes each |
| `$C900` | sprite list, in the video processor's format |
| `$CB00` and below | stack; 36 bytes at most in our measurements |
| `$D000` | tilemap being prepared |

This layout pays off when saving. Everything that describes the game in progress lies between `$C300` and `$C6FF`: saving or resuming means copying this 1 KB block to or from the cartridge's battery-backed memory. `$C316` holds the mode to resume.

Heroes and monsters have the same record, so the same helper routines serve both. Register `IX` or `IY` points to the record; moving to another fighter means adding 16.

Sprites follow the same principle. A record holds a type; `$576A` calls that type's behaviour through the table at `$5827` (22 behaviours). Here again, one behaviour prepares the record and then moves on to the next number. It is the main loop's state machine on a small scale.

## 4. Rules: tables rather than tests

*Idea.* Modes, jobs, sprites, item effects, spells, monster actions and scenes are all chosen the same way: a number, a table of addresses, a jump. Routine `$00E6` takes care of it almost everywhere; jobs and scenes have their own copy of the method. Adding a case means adding a row.

The values are data: monsters, weapons, prices, level curves, encounters. See [battles](battles.md), [items](items.md), [magic](magic.md) and [map](map.md).

One sizeable exception: **scenes are code**. Each inhabitant is a small Z80 program, picked from the table at `$4773`. There is no script language. This is direct and without limits, but the same chain "if flag, say this" is written again and again across 182 scenes, and the smallest conditional line needs a programmer.

## 5. The cartridge: a window onto 512 KB

*Machine.* The Z80 sees 64 KB. The cartridge holds eight times more. Writing a number to `$FFFF` makes one of the 32 banks of 16 KB appear at `$8000`.

| Addresses | Content |
|---|---|
| `$0000` to `$7FFF` | banks 0 and 1, always visible: the code |
| `$8000` to `$BFFF` | one bank of choice: data, or the sound driver |
| `$C000` to `$DFFF` | RAM |

The rule is simple: **the code stays, the data passes through**. A routine therefore never risks making itself disappear. The only exception is the sound driver, which lives with its music in bank 12. The interrupt installs it, calls it, then puts back the bank the game was using.

The price:

- a piece of data is designated by three bytes, a bank number and an address;
- two pieces of data used together must fit in the same bank;
- the code and its tables share 32 KB, already full: 27,659 bytes of instructions, the rest in tables;
- only about 0.5% of the cartridge is left unused at the end of the banks.

| Banks | Main data |
|---|---|
| 2, 3 | texts, names and rule tables |
| 4, 5, 7, 8, 9, 28 | dungeon images and tilemaps |
| 6, 19, 21, 27 | inhabitants |
| 10, 11, 17, 19, 20, 25, 26 | monsters |
| 12 | sound |
| 13, 14, 22, 24, 29 | maps and their tiles |
| 9, 11, 13, 15 to 17, 19, 20, 22, 23, 26, 27 | backdrops |
| 18, 29 to 31 | pictures |

## 6. The budget of a frame

A frame lasts 59,736 cycles at 60 Hz. The video processor only accepts fast writes while it is not drawing: 70 lines out of 262, or 15,960 cycles.

Share of the time in each situation, running the original code at 60 Hz:

| | Waiting | Interrupt | Game |
|---|---|---|---|
| Map, standing | 79% | 14% | 7% |
| Map, walking | 69% | 19% | 13% |
| Dungeon, standing | 87% | 12% | 1% |
| Dungeon, turning | 10% | 15% | 75% |
| Battle | 80% | 14% | 5% |

The game therefore spends most of its time waiting. Only one moment saturates the machine: turning and walking in dungeons, with one view every 6 frames. That is where the optimisation effort went, see [dungeons](dungeons.md).

Sending a dungeon view shows how the machine shapes the code. It writes 1,536 bytes, too many for the 15,960 cycles available. It therefore starts with 896 bytes using `OUTI` instructions in a row, at 16 cycles per byte, then continues while the screen is being drawn with a loop at 26 cycles per byte. That this slowdown is deliberate, to respect the video processor's pace, is an inference.

## 7. 60 and 50 Hz: the game does not compensate

At startup, `$0318` counts loop turns between two frames. At 50 Hz the count exceeds 2,048 and `$C20A` receives 0; at 60 Hz it receives 255.

This flag is read in only one place: at the start of the interrupt, which waits about 6,600 cycles longer at 50 Hz. The reason for this wait is not established. No speed is corrected.

| On a European console | Effect |
|---|---|
| Music, sound effects, text, animations | 17% slower |
| Pitch of the notes | 0.9% lower, the clock being slightly slower |
| Dungeon views | 9.4 per second instead of 9.9: here the processor is the limit, not the screen |

The explorer's 60 Hz / 50 Hz setting applies these rates to sound, scenes, battle animations and dungeons.

## 8. What belongs to the machine

These methods make sense on a Z80 in 1987 and would not elsewhere:

- **Everything is global.** A routine receives its arguments in registers or at fixed addresses, and leaves its result in the same way. One has to know what each routine destroys.
- **Popping the caller.** When a battle is lost, `POP HL` throws away the return address, and the whole scene stops without a test at each level. It works, but the call says nothing about this way out.
- **Entering a routine in the middle**, to share its end.
- **Unrolling the loops** that send to video memory, to save 10 cycles per byte.

## 9. A game on this architecture, in order

The order of construction the dependencies suggest, from foundations to content:

1. startup, interrupt, waiting for a frame, job table;
2. controller, copies of the palette and sprites, tile unpacking;
3. main loop and its modes, in prepare / run pairs;
4. sound driver, called by the interrupt and commanded through a single cell;
5. text, windows, menus;
6. records and rule tables: heroes, monsters, items;
7. map, dungeon, battle;
8. scenes.

Calls from one area to another go in this direction. Text is the most requested, with 434 calls from elsewhere, then windows (157) and display (108). Scenes request the most (339) and serve almost no one.

## Reliability

| Statement | Support |
|---|---|
| Time per frame, stack, dungeon pace, 50 Hz | measured on the original code by `tests/timing.js`; a few situations, not the whole game |
| Battle rules, spells, maps, dungeons | compared with the original code, see each page |
| Sequence of modes, jobs, pause, banks | read in the code |
| Idea or machine, order of construction | interpretation |

Of 449 routines, 62 were rewritten and compared; 385 were only read. This page is enough to understand and to build a similar game, not yet to reproduce this one exactly.
