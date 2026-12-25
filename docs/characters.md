# Characters, vehicles and movement

The explorer's Characters tab shows every image of the party and the vehicles, and runs the real game on the map: you walk, board vehicles and travel. Addresses: USA/Europe Rev 3 version.

## The party

| | Size | Images | Bank 28 |
|---|---|---|---|
| Alis | 16 × 24 pixels | 14 | `$8000` |
| Noah | 16 × 24 | 13 | `$8A80` |
| Odin | 16 × 24 | 14 | `$9440` |
| Myau | 16 × 16 | 16 | `$9EC0` |

The images are not packed. Video memory only holds one per character: at each change, the interrupt sends the next one (`$61F5`), 192 bytes, 128 for Myau. This is also why the game needs only 22 tiles for the whole party.

A table gives, for each direction, the standing image and four walking images (`$5A13` Alis and Odin, `$5A27` Noah, `$5A3B` Myau). The image changes every 8 frames. The cycle is A, B, C, B: three drawings are enough for four beats.

## Walking

**The hero does not move, the world does.** The leader stays at the centre of the screen. Routine `$714D` scrolls the map by one pixel per frame, and refuses any new direction until the 16 pixels of the cell are done. A cell therefore lasts 16 frames, a little over a quarter of a second at 60 Hz.

**The line.** The order is always Alis, Noah, Odin, Myau, without the dead (`$0CA6`). On each new cell, everyone takes the direction just followed by the one ahead (`$5A98`). There is no history of positions: a single remembered direction per character is enough.

**The inhabitants of the towns do not walk.** They are blocks of the map, with an entrance that triggers their scene.

## The vehicles

| | On foot | LandRover | Hovercraft | Ice digger |
|---|---|---|---|---|
| Code in `$C30E` | 0 | 4 | 8 | 12 |
| Speed | 1 pixel per frame | 2 | 2 | 2 |
| Space | 1 cell | 2 × 2 | 2 × 2 | 2 × 2 |
| Blocked by attribute | 1 | 1 | 2 or 8 | 1 |
| Where | everywhere | planets | water of Palma and Motavia | Dezoris |
| Encounters | 1 cell in 16 | 1 in 64 | 1 in 64 | 1 in 64 |

- **A single image per direction**, 512 bytes each (bank 18, `$8000`). Wheels and air cushion are animated by rotating three palette colours (`$7C18`), every 4 frames.
- **The hovercraft only travels on water.** Dry land carries attribute 2, which stops it. It opens 6,386 cells out of 12,288 on Palma, more than half of the planet; on foot, only 4,764 can be walked.
- **The ice digger changes the map.** As it moves forward, it replaces blocks `$D8` to `$DF` with `$D7` in the copy held in RAM (`$756C`). The passage disappears when the screen is loaded again; this was read in the code, not checked in play.
- **Boarding** requires four free cells. The game tries 4 positions around the party for the LandRover and the ice digger (`$7656`), 8 for the hovercraft (`$76C1`), then shifts the party. No vehicle starts in a town.

## The journeys

**The spaceships** (modes 4 and 5) follow eight fixed routes, table `$0ABF`, nine bytes each: departure, fly-over, arrival. All last 1,617 frames, or 27 seconds. The game scrolls faster and faster, shows space, then does the same in reverse. A button cuts it short. The passenger ship serves routes 1 and 2, the party's own ship the other six.

**The moving walkways** (modes 14 and 15) link the towns of Palma and Motavia to their spaceports. The game simply simulates a button held for a number of cells fixed in advance (table `$0F0C`).

**Winged Myau** has his own scene, `$4517`.

## In the explorer

The explorer prepares a game in memory, then lets the main loop run. Choices made:

- random battles are off at first, on the map and in dungeons: the game's roll always answers "no". The "As in the game" setting restores them: 1 chance in 16 per cell on foot, 1 in 64 in a vehicle, 25 in 256 in dungeons, on every step and every quarter turn, on floors that have monsters and if the cell ahead is free. Story battles, guardians and the sand traps of Motavia remain in both cases. Some places have no monsters at all, such as the surroundings of Camineet; the page says so;
- a vehicle can be chosen without owning the item, but the checks on room and place are the game's own;
- entering a town, a dungeon or a scene works, since it is the game;
- there is no sound.

## Checks

`tests/movement.js` compares the passability rule with routine `$74E4`: 60,000 random moves on the three planets, on foot and in each vehicle, without a difference, on both versions. The 71 images shown are those the game sends to the video processor. Speeds are measured by running the game. The same test counts rolls and battles with and without encounters. Over 4,002 rolls recorded separately, 267 fell below the threshold, for 250 expected.
