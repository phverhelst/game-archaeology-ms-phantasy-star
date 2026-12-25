# Dialogue

Addresses: USA/Europe Rev 3 version, unless stated otherwise.

## Where the texts are

| Block | Address | Content |
|---|---|---|
| Table of lines | bank 2, `$8000` | 341 pointers; the code names a line by twice its rank |
| Lines | bank 2, `$82AA` | dialogue of the inhabitants |
| Narration | bank 2, `$B49B` | texts under the pictures, referred to by address |
| Dictionary | bank 2, `$BA81` | 128 words |
| Messages | bank 12, `$B108` | battle, items, shops, referred to by address |
| Scripts | `$4773` | 182 routines, one per scene |

## The text code

| Byte | Effect |
|---|---|
| `$20` to `$5A` | a letter; `$40` is the apostrophe |
| `$5B` to `$5E` | name of the character, monster or item, or number |
| `$5F` | clears the box |
| `$60` | next line |
| `$61` | waits for a button, then next line (next page in a narration) |
| `$62` | end, without waiting |
| `$63`, `$64` | end after half a second, after 208 frames |
| `$65` and above | end after a button |
| `$80` to `$FF` | a whole word from the dictionary |

The box is 18 letters wide. The text wraps by itself after the eighteenth, without looking where the word ends: the authors therefore fitted their sentences by hand.

**The dictionary.** The 128 codes are used 1,369 times and save about 4.6 KB, after deducting the dictionary's own cost. The texts take 17.6 KB. `THE ` and `YOU ` come first.

**Colour.** The letters use the backdrop palette. In every map and scene palette, colour 1 is black and colour 2 white; dungeons keep these colours from the map.

## A scene

Each inhabitant is a small routine, not a table row. The game picks it by number (`$474B`), and it chains lines, questions, inventory checks and battles. The memory of the adventure fits in a few bytes from `$C501`: told about the flute, building of the spaceship, Lassic defeated…

The explorer walks through these routines and notes the conditions common to every path leading to a line. It can also **play the scene**: it prepares a game in memory, then lets the game's main loop run in the simulated Z80. The picture comes from video memory.

## The Japanese version

The code is found by tracing both versions in parallel: `code/addresses_jp.tsv` gives, for 447 of the 449 routines, the address of the same routine in Japan. Only two are missing: the dictionary, specific to the English translation, and a sound routine split in two because of the FM chip.

The texts are in katakana, one letter per byte from `$00` to `$4E`, without a dictionary. Commands run from `$4F` to `$58`. The table of lines is in bank 2, at `$80B2`, and the messages are in the same bank. **Line numbers are the same in both versions**: with both ROMs loaded, the explorer shows each line in both languages.

## Texts the game never shows

| Text | USA/Europe | Japan |
|---|---|---|
| A bad feeling (line 283) | unused | unused |
| Magic without effect, blank stare, leaving, prayer (four messages) | unused | unused |
| Congratulations from the inhabitants (lines 318 to 320) | unused | absent: these numbers point to line 321 |
| Rumour about a crystal that blocks magic (line 141) | end of line 140 | complete text, unused |
| "Wrong password, please check again" (`$B72B`) | absent | unused |

Two things follow.

- **The congratulations were written for the West.** Three numbers without text in Japan were given lines for the end of the game, but no scene calls them. They seem to have been added, then forgotten; this is an inference.
- **A password system was probably considered.** Only its error message remains. The cartridge finally saves to battery-backed memory.

In addition, 67 entries of the Western table point into the middle of a displayed line (69 in Japan). They no longer serve any purpose; they may have been used when these texts were split over several boxes.

## Checks

`tests/dialogue.js` makes the original code display every text and compares it, letter by letter, with the explorer's: no difference in the 519 Western texts or the 517 Japanese ones. The 182 scenes of each version are then played to the end in the simulated Z80.

## Limits

- 8 scripts have no known place. They are played in a default backdrop.
- The conditions shown are deduced from the code. They are right when the explorer recognises the test; an unrecognised test is passed over in silence.
- The simulated screen reproduces neither raster effects nor the flaws of a real console. Scenes play without sound.
- The prepared adventure is simplified: starting equipment, level of your choice.
