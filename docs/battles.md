# Battles

Code addresses: USA/Europe Rev 3 version. The explorer's simulator follows these rules in the exact order of the game's draws.

## One blow

Attack and defence each go through a roll (`$1279`), which returns a value between about 75 and 100% of the statistic:

```
roll(x) = x/2 + x/4 + random × (x/4) / 256       integer divisions, random from 0 to 255
gap     = roll(defence) − roll(attack)
```

| Gap | Result |
|---|---|
| negative | damage = attack − defence, from the rolls |
| 0 to 15 | glancing blow |
| 16 or more, odd | glancing blow |
| 16 or more, even | miss |

A glancing blow is worth 1 to level + 1 points for a character, half that for a monster. In both cases it is the **character's** level that counts: gaining levels therefore also increases the glancing blows one takes.

Consequence: even against overwhelming defence, one never misses more than half the time.

| Attack 100, level 20, against a defence of | Miss | Average damage per action |
|---|---|---|
| 60 | 0% | 35.0 |
| 80 | 0% | 17.9 |
| 100 | 4.0% | 9.4 |
| 120 | 29.2% | 7.4 |
| 160 | 50.0% | 5.5 |

## Guns

The needle gun, the heat gun and the laser gun ignore these rules. They take 5, 10 or 20 points from **every** monster, with no roll, no miss and no regard for defence (`$1EEE`). Their equipment value (18, 30, 50) is therefore useless for a plain attack in battle. Against Dark Falz, only the first living body is hit.

## A turn

The four characters and the eight monster places are shuffled every turn (`$18F2`): there is no speed statistic. A failed escape or a failed talk costs the whole party its turn.

Number of monsters: between 1 and the monster's value, capped at twice the size of the party.

## Monster behaviour

Three bits of byte 30 of the record choose among eight routines (`$12C4`).

| Type | Behaviour | Monsters |
|---|---|---|
| 0 | plain attack | the majority |
| 1 | 1 time in 4, binds a character | SCORPIUS, RD.SLIME, LICH… |
| 2 | heals itself by 80 points under 30 HP, otherwise 1 time in 8 | BL.SLIME, GD.DRAGN |
| 3 | 1 time in 16, attack raised by half | WERE BAT, LEECH, REAPER |
| 4 | 1 time in 4, two fireballs of 7 to 10 points | GIANTFLY, SORCERER, TARZIMAL… |
| 5 | 1 time in 4, 25 to 40 points to the whole party | MAGICIAN, MARAUDER |
| 6 | instant death of a character with every action | MEDUSA |
| 7 | 240 to 255 points to the whole party with every action | LASSIC |

**Medusa.** The mirror shield only protects if Odin carries it, and only while Odin is alive.

**Lassic.** The crystal in the inventory turns his lightning into an ordinary attack on each character. Without it, no character has enough hit points to survive: the maximum is 218.

**Dark Falz.** His record always sets two monsters. The final battle therefore pits the party against two opponents of 255 hit points, each acting in turn.

**Gold dragon.** If Myau, who carries the party in flight, dies under its blows, everyone dies.

## How it is programmed

The complete code can be read in the explorer's Code tab, Battle area, with comments above the important passages. The principles:

**One 16-byte record per fighter.** The four characters are at `$C400`, `$C410`, `$C420` and `$C430`, followed by the eight monsters from `$C440`. Same layout for all: state, hit points, magic, experience, level, maximums, attack, defence, equipment, turns left bound. The address of record A is obtained by multiplying A by 16 (`$187D`), and bit 0 of the state answers the question "is it alive?". Almost every battle routine begins with that call.

**The loop (`$100F`).** Four stages: choosing actions, shuffling the order, running the twelve actions, checking after each one. An index from 0 to 3 leads to `$1148` (hero), an index from 4 to 11 to `$128C` (monster).

**A blow without needless multiplication.** `$1279` computes half and a quarter of the statistic by shifting. A single multiplication (`$0429`) weights the quarter by the random number.

**Negative damage.** `$121D` computes defence minus attack. If the result is negative, it already holds the damage in the right form: it only has to be added to the hit points. The processor's carry flag is used twice, first to know whether the blow lands, then to know whether the victim survives. Guns follow the same convention: `$FB` means −5.

**A free draw.** The "miss half the time" does not call the random generator. It reads the parity of the gap, already computed.

**Repeated draws.** To aim at a living monster, the game draws one place out of eight and starts again while it is empty. This is short to write and unbiased, but its duration varies.

**Behaviours by jump table.** Three bits of the monster's record choose one address out of eight (`$12C4`).

## Experience

Each survivor receives the full experience, undivided. A battle gives a single level at most, even if the experience is enough for two (`$17A2`); the level owed comes with the next battle.

## An error in the Japanese version

The monster records and level tables of the two versions are identical, names aside, except for one value: Myau's attack at level 30, at ROM `$FA88`.

| Myau's level | 26 | 27 | 28 | 29 | 30 |
|---|---|---|---|---|---|
| USA/Europe | 82 | 83 | 84 | 85 | 86 |
| Japan | 82 | 83 | 84 | 85 | **36** |

In the Japanese version, Myau therefore loses 49 points of attack on reaching the maximum level. The series of values points to a typing error, corrected for export.

## Drawing the monsters

74 monsters for 34 sets of drawings: the rest comes from palette changes. Each monster is made of 8 × 8 sprites (bank 21), completed for the largest ones by a piece of tilemap (bank 24). Its attack is a list of images with a shared delay, in bank 3.

The layout table starts at ROM `$CFDF`, 24 bytes per entry. Monster records: `$C69F`, 32 bytes.

## Checks

`tests/battle_reference.c` makes the original code play complete battles with imposed randomness. The explorer replays the same ones.

- 20,000 battles, with random monsters, levels, equipment and party sizes: same outcome, same number of turns and draws, same final hit points for everyone;
- 74 monster images identical to the pixel to those the game composes.

Not checked: items, talking and running away, which the simulator does not use. Experience and level gains are described from reading the code. For spells, see [magic](magic.md).
