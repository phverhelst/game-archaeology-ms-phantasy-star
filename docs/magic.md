# Magic

Addresses: USA/Europe Rev 3 version. Rules and data are the same in the Japanese version.

## The data

| Data | Address |
|---|---|
| Cost of the 18 spells | `$1DDC` |
| Battle spells of Alis, Myau and Noah, five places each | `$1A57` |
| Spells usable outside battle, same layout | `$1DEF` |
| Maximum magic and number of spells, per level | ROM `$F8AF`, bytes 3, 6 and 7 of each row |

A character does not learn a spell: the number of open places in their list grows with the level. Odin has none.

## What each spell does

| Spell | Cost | Effect |
|---|---|---|
| HEAL, CURE | 2, 6 | restores 20 or 80 hit points |
| FIRE | 4 | two fireballs of 7 to 10 points, random targets |
| WIND | 12 | three projectiles of 9 to 12 points, random targets |
| THUN | 16 | 25 to 40 points to each monster |
| WALL | 6 | stops blows; protection of 6, minus 0 to 3 per attack |
| PROT | 10 | the same, and also stops fire and lightning |
| ROPE | 4 | binds; certain if Alis's attack matches the monster's, otherwise three times in four |
| TERR | 2 | a quarter less attack; 178 chances in 256, and only if Alis's attack is high enough |
| HELP | 10 | half as much attack again for an ally |
| BYE | 2 | certain escape, except from monsters that forbid it |
| CHAT, TELE | 2, 4 | talk to monsters; TELE also detects traps |
| TRAP, OPEN, EXIT, FLY, RISE | 2, 4, 4, 8, 12 | traps, doors, exit, travel, resurrection |

## Findings

- **No attack spell takes defence into account**, like the guns.
- **FIRE is the best buy against few monsters**: 4.3 points of damage per magic point, against 2 for THUN on a single target. THUN takes the lead from three monsters on.
- **Everything goes through Alis.** ROPE, TERR and CHAT compare Alis's attack, even when Myau or Noah casts the spell, and even if Alis is dead.
- **A failed spell is still paid for.**
- **Spell number 0 would freeze the game**: its routine jumps to itself. Myau's list holds that zero in fifth place, but he never opens more than four places.

## Checks

`tests/magic.js` casts the spells with the original code, 3,000 times each, on both versions: minimum, maximum and average damage, cost and success rate match. TRAP, OPEN, EXIT, FLY, RISE, CHAT and TELE are described from reading the code.
