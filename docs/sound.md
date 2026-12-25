# Sound

Addresses: USA/Europe Rev 3 version, except the FM part. The sound driver takes the start of bank 12 (`$8000` to `$88xx`), with its data after it. It is the only code outside banks 0 and 1.

## The chip

The SN76489 has three square channels and one noise channel. Each square channel has a 10-bit frequency and a 4-bit volume, without an envelope. Everything else, vibrato, attacks and fades, is done by software, which rewrites the registers every frame.

## The driver

The game leaves a number in `$C004`. Every frame, the interrupt calls `$8043`, which reads the request and advances the channels.

| Number | Effect |
|---|---|
| `$81` to `$94` | music |
| `$A0` to `$CF` | sound effect |
| `$D0` to `$D4` | continuous noise |
| `$D5` to `$D9` | command: fade, stop, return to the previous tune |

The driver handles fifteen logical channels of 32 bytes for four real ones. A sound effect silences the music channel it replaces, but the latter keeps advancing unheard: it resumes in the right place.

**Two tunes at once.** Battle, narration, church and shop use a second set of channels. The music of the place is set aside, then fades back in where it had stopped (`$8196`).

## A score

A channel is a series of bytes: `$80` to `$DF` for a note, below `$80` for a duration, `$EE` to `$FF` for one of the 18 commands.

| Command | Role |
|---|---|
| `$F6` | jump |
| `$F7` | counted loop |
| `$F8`, `$F9` | call a pattern, return |
| `$F2` | end of the channel |
| `$FA`, `$EE` | note duration |
| `$FB` | transposition |
| `$EF`, `$FE`, `$FF` | volume |
| `$F4`, `$F5` | choice of vibrato, choice of envelope |
| `$FC` | pitch slide |
| `$FD` | raw frequencies, for sound effects |
| `$F3` | noise type |
| `$F1` | fade |

`$F0` turns on two envelope bits whose effect is not established.

## Lengths

The player follows the driver's state until it finds it identical again: the loop is therefore found, not estimated. For Lassic and Dark Falz it is right to within one frame.

| Tune | Length until it repeats | Repeats from |
|---|---|---|
| Title | 40.1 s | 12.8 s |
| Palma | 51.3 s | 12.8 s |
| Motavia | 52.9 s | start |
| Dezoris | 51.3 s | 19.2 s |
| Dungeon | 65.2 s | 26.7 s |
| Battle | 30.4 s | 4.8 s |
| Lassic | 38.4 s | 12.8 s |
| Dark Falz | 25.6 s | start |
| Ending | 65.1 s | does not loop |

Lengths at 60 Hz. At 50 Hz the game corrects nothing: everything lasts 21% longer and sounds 0.9% lower. The explorer's frame rate setting lets you hear it.

## The FM chip of the Japanese version

The Japanese Master System contains a YM2413, a Yamaha chip with nine FM channels. The game looks for it at startup by reading port `$F2` and notes the result in `$C000`. It then uses one chip or the other, never both: with FM, the SN76489 only receives mutes.

**Two scores.** Each tune has one header per chip: table `$8338` for the SN76489, `$83CA` for the YM2413. The pieces have the same length, to within a few frames. In FM they go from four channels to six melodic channels and a rhythm section: the chords are richer, and two channels often double the melody. Battle, narration, church and shop have only four melodic channels. "Town" has no percussion.

**Factory sounds.** The game never writes an instrument of its own. It draws on the fifteen sounds built into the chip: clarinet, organ, vibraphone and acoustic bass for Palma; oboe, electric guitar, trumpet and harpsichord for Dark Falz.

**What is left in the West.** The Western version no longer writes anything to the FM chip. Yet it still reserves the first three 32-byte channels (`$C00E` to `$C06D`), those the Japanese version uses for FM. The Western driver therefore seems to be the old one, trimmed down; this is an inference.

**On the SN76489**, 19 of the 20 tunes and 50 of the 53 sound effects are identical, byte for byte, in both versions. The tune that differs is Motavia's.

## What the two syntheses are worth

| | SN76489 | YM2413 |
|---|---|---|
| Code | written for this project | [emu2413](https://github.com/digital-sound-antiques/emu2413) by Mitsutaka Okazaki, MIT licence |
| Internal rate | 223,722 Hz, averaged to 44,100 Hz | 49,716 Hz, that of the chip |
| Origin of the timbres | the ROM | the chip: the game only gives a number |
| Fidelity | good, very simple chip | depends on the emulator; the percussion sounds come from a related chip, the VRC7 |

Shared choices: 59.92 frames per second, or 49.70 with the 50 Hz setting; writes of one frame grouped at the same instant; no filter and no console saturation. The level of the two chips is set for comparable listening, not measured on a machine.

## Checks

`tests/fm_reference.c` plays the 73 sounds of the Japanese version, with and without FM, in the reference Z80 core and in a normal build of emu2413. Writes to both chips and the FM waveform are identical to the explorer's in all 146 cases: this validates the integration, not the resemblance to a real console.

`tests/cpu_reference.c` runs the driver in a reference Z80 core. For the 20 tunes (4,000 frames) and the 53 sound effects (300 frames), the bytes sent to the chip and the number of cycles are identical to the player's.

Not checked: the synthesis itself, written from the known behaviour of the chip and never compared with a recording of a real console.

The tunes were identified with the help of Maxim's disassembly. The names of the sound effects come from the code and tables that request them: weapons and spells at `$5BF1`, monster attacks in the last byte of their layout. Twelve numbers are requested nowhere: `$B4` to `$B6`, `$B8`, `$BE`, `$C4`, `$CD` to `$CF`, `$D2` to `$D4`.
