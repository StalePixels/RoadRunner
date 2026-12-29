# The original: map and rules

The original is `ROADRUNN.TAP`, 50312 bytes, a game of 1991 for a 48K or a 128K Spectrum. `tools/map/map.json` has every part of the file with its place, `tools/map/make.py` writes it, and `tools/map/check.py` decodes it all from the player's file and lists the bytes that are in no item. Addresses here are those of the original.

## From the file to memory

The loader puts the fourth block at 0x4000, 45736 bytes, and starts the game at 0xF040. On a 128K it puts the fifth block in bank 3 at 0xC000. Nothing is packed or changed.

```
offset in the file = 797 + (address - 0x4000)          the game
offset in the file = 46537 + (address - 0xC000)        bank 3
```

The byte at 0x5B38 is 1 on a 128K. The game then has music and AY effects. On a 48K it has beeper effects. The enhancer is the 128K version.

| Address | What |
|---|---|
| 0x4000 | the loading screen |
| 0x5B00 | 8 addresses of the plot routines, by `type` |
| 0x5B10 to 0x5B4A | state |
| 0x5B4B | the size of the beak, then the jump curves |
| 0x5D00, 0x5D80 | the maps of the two rooms, 16x8. The last 2 columns are not shown |
| 0x5E00, 0x5F00 | the maps of the two runs, 32x8 |
| 0x6080 to 0x627F | the things, 16 records of 32 bytes |
| 0x6300 | 71 tiles, 32 bytes each |
| 0x6BE0 | their colours, 4 bytes each |
| 0x6D00 | the state of the effects, their records from 0x6D55, their curves from 0x6DC5 |
| 0x7A00 | each byte with its bits in the other order, to mirror a picture |
| 0x7B00 | 46 addresses of templates |
| 0x7B5C | what the enemies throw: 4 lists of 4 addresses |
| 0x7B9A | the templates, 8 bytes each |
| 0x7D0A | tables of pictures |
| 0x7E00 | the fall of the Coyote, 16 records |
| 0x7E66 | the events of the scenes |
| 0x8BA7 | the scripts of the things |
| 0x8EE1 to 0xBCF0 | the sprites |
| 0xBCF1 | the pieces of the energy bar |
| 0xBD19, 0xBE93, 0xC043 | the Road Runner, the Coyote, the middle of the panel, each with its colours after it |
| 0xC3D9 | the view of the fall, then its pictures from 0xC6F9 |
| 0xCEB5 | the texts |
| 0xD3A0 | the records that a scene starts with |
| 0xD415 | the map of the gorge, 5x5 |
| 0xD42E | the code |
| 0xF000 | the name of each key |
| 0xF028 | the 3 sets of controls |
| 0xF148 | the menu |

## Pictures

- **Sprites:** an AND byte before each pixel byte. The first row goes from left to right, the second from right to left, and so on in turn. A set bit is dark. The size comes from the plot routine: `type` 0 and 4 are 3 bytes wide, 2 is 2 bytes, 6 is 5 bytes. The height is that of the thing. `type` 0 draws on the screen, and the others in a buffer of 224x128 pixels.
- **Tiles:** 16x16, 2 bytes for each row, with no AND bytes. The colours are for the cells at the top left, top right, bottom left and bottom right.
- **Room and gorge maps:** a number has its low 3 bits at the top: tile = (byte AND 31) × 8 + (byte >> 5). A run has plain numbers.
- **A run** repeats after 31 columns. Column 31 is a copy of column 0, for the edge. Rows 0 and 1 are black on cyan, and the others black on yellow.
- **The view of the fall** is 80x80 with no AND bytes.
- **Fall record:** address on the screen, half of the rows, bytes across, address of the picture. Records 7 to 10 are off the screen.

The play area is 224x128, at pixel 16, 8 of the screen. The x of a thing is that of the screen, and its y counts from the top of the play area.

## Scenes

There are 8, from 0 to 7. An even one is a room: the player goes left and right, and it lasts 1:30. An odd one is a run: the ground goes 4 pixels to the left in each pass, the player only jumps, the Coyote is behind him, and it lasts 1:00. The scene is done when the clock goes below 0:00. Each scene has 8 bytes at 0xD3D5: map, events, what is thrown, and 2 bytes of 0. Scenes 5 and 7 have the same events.

A new game has 3 lives, energy 8 and no points. After a lost life the energy is 8 again and the scene starts again. After scene 7 the game is won, and it ends.

A second of the clock is 17 passes. The clock does not run when the energy is 0.

**Time of a pass:** 3 frames of 1/50 s in a room. In a run 3 frames, and sometimes 4: 3.12 on average.

**Order in a pass:** count of passes, scroll, player, seed, events, things in their order from 2 to 15, shown energy, item time, clock.

## Things

The 16 records are: 0 the player, 1 the seed, 2 to 15 the others. In a run, 2 is the Coyote.

| Offset | What |
|---|---|
| 0 | flags. 0x01 on, 0x02 one picture, 0x04 animated by its count, 0x08 by y, 0x10 mirrored, 0x20 two pictures by x, 0x40 the Coyote who follows, 0x80 touches nothing |
| 1 | type |
| 2, 3 | x, width |
| 4, 5 | y, height |
| 6 | count of the animation |
| 7, 8 | a picture, or a table of pictures |
| 9, 10 | speed in x and in y |
| 11 | direction: 1 right, 2 left, 4 down, 8 up |
| 12 | time |
| 13 | what it gives: energy, or the number of an item |
| 14 | wait before the next throw, or before it comes back |
| 15 | 0x01 follows a script, 0x02 throws, 0x04 bursts, 0x08 has a time, 0x10 is an item, 0x20 knocks the player, 0x40 its y counts from the player's, 0x80 comes back |
| 16 | 0x01 it ends, 0x04 it is away |
| 18, 19 | wait and repeats of the script |
| 20 | its y at the start |
| 21, 22 | place in the script |

**Picture of a thing:** table entry (count >> 2) AND 3, or (y >> 2) AND 1, or (x >> 2) AND 1, or (x >> 2) AND 3. The odd pictures by x have the thing 4 pixels further to the right, because the plotter works in bytes. A mirrored thing is 8 pixels further to the right, and takes its pictures from the other end.

**Template:** flags, type, width, height, table (2), time, what it gives.

**Event:** time in passes (2), template, x, y, byte 15, script (2). The list ends with 0xFFFF. A new thing takes the first free place from 2 to 11. When there is none, the original goes on 2 bytes later and reads the rest of the list from there.

**Touch:** two boxes touch when their spans overlap in x and in y, in 8-bit numbers that wrap. A player who ducks counts 8 pixels lower.

### A thing in a pass

1. The Coyote who follows: a count goes down from the energy. At 0 it starts again, and he goes 2 pixels to the right, to 0xDE at most. Go to 7.
2. Away: count down. Then it comes back at x 0 when it goes right, else at 0xF0, with y at the player's y plus its own.
3. Ending: when its count is 15, 100 points (200 with double points) and it goes. Else go to 7.
4. Script, when it has one and does not wait.
5. Time: at 0 it ends. One that bursts shows 4 pictures (0x7DAE), another one goes.
6. Move. With x in 0xF0 to 0xF7 it goes, or is away for its time when it comes back. With y at 0x70 or more it hits the ground: a burst, or a puff (0x7DB6).
7. Touch with the player:
   - one that knocks: when he stands or walks, he slides 8 pixels in each of 2 passes the way he looks;
   - one that hurts: nothing when he has item 8. Else its energy is added, which is below 0, and it touches nothing any more. The Coyote takes all the energy, and the player is caught;
   - an item: below.
8. Animation, then a throw: when the wait is over, the player is less than 64 pixels away, and the random number is 0x90 or more. Entry (random AND 6) of the scene's list, at x + 8 and y + 16, in the first free place from 8 to 11. Then a wait of 28 passes.

### Items

| Number | What it does |
|---|---|
| 1 | speed 8, and a short jump |
| 2 | speed 2, and a slow jump |
| 3 | double points |
| 4 | double energy, also what is lost |
| 5 | energy 16, at once |
| 6 | a life, 9 at most, at once |
| 7 | a high jump |
| 8 | nothing hurts him |
| 9 | he cannot jump or peck |

An item with a time lasts 112 passes, and then speed 4 and the normal jump are back. Item 0 is an apple. Every item gives 200 points, or 400 with double points, and shows the number for 16 passes. In a run it goes at once.

### Scripts

One byte each, then its values. A script runs until a command that ends the pass.

| Byte | Values | What |
|---|---|---|
| 0x10 | passes, direction | wait with this direction. Ends the pass |
| 0x11 | n, back | repeat n times |
| 0x12 | back | go back |
| 0x13 | address | go to |
| 0x14 | speeds | x in the high half, y in the low half |
| 0x15 | table, flags | another picture |
| 0x16 | type, dx, width, dy, height | another shape |
| 0x17 | | mirror |
| 0x19 | address | go to when the player is right of it, or at its x |
| 0x1A | n, address | go to when the player is less than n pixels away |
| 0x1B | template, dx, dy, byte 15, script | a new thing |
| 0x1C | | the end |
| 0x1E | address, value | write a byte |
| 0x1F | | the end, and thing 3 goes |
| other | | the byte is the direction. Ends the pass |

"Back" counts from the address of its own byte. Two scripts so go back to a value of 0x14, and that byte, 0x21, is then a direction.

## The player

Start: x 0x78, y 0x60, 20x32 and speed 4 in a room; x 0x80, y 0x46, 16x32 and speed 0 in a run. x stays from 0x10 to 0xDF.

- **Energy** is from 0 to 47. The shown energy goes 1 up or down in each pass. An energy of 0xF0 or more after a change is below 0, and becomes 0. At 0 the scene is lost: at once, or when the Coyote has caught him, after the Coyote's script at 0x8E76.
- **Jump:** the bytes of a curve are added to y until 0x80. The curves start at 0x5B4F, 0x5B63, 0x5B6E and 0x5B95. In a room he can turn and move in the air.
- **Duck:** for as long as the key is down, and not in the air.
- **Peck:** 4 passes, one for each press of fire. The beak is a box of 8x8 at y + 24, and at x + 12, or at x when he looks left.
- **Seed:** a heap comes 80 passes after the last one went (64 at the start of a scene), at a random x, and stays for 112 passes. Half of them are bad: (random AND 15) of 8 or more. 16 pecks eat a heap. A peck of good seed gives 1 energy and 10 points, and one of bad seed takes 1 energy.
- **Random number:** a = clock tick turned left by 3 bits, XOR R, XOR low byte of the passes, then turned left by 1 bit. R is the refresh register.

## Controls

A set at 0xF028 has the address of its line in the menu, 1 for a Kempston joystick, and 5 keys: left, right, up, down, fire. A key has the half row in bits 0 to 2, from SPACE's upward, and its place from the inner key outward in bits 3 to 5. The start-up has O, P, Q, A and SPACE. Left counts before right, and up before down. F stops the game until fire. In the menu H, E, L and P together give endless energy, and the Coyote then stays where he is.

## Texts

A text is a list of codes and letters. Bit 7 of the last letter ends it.

| Code | Values | What |
|---|---|---|
| 0 | column, row | go to |
| 1 | colours | normal letters in these colours |
| 2 | colours above, below | letters of 2 rows. With 0xFF there is one value, and the colours stay |
| 3 | | normal letters, colours of the page |
| 4 | address | another font. 0xD248 is that of the frame, from the letter `#` on |

The font is that of the ROM at 0x3C00, with each row also drawn 1 pixel further to the left.

The menu is there once, after the load. After it, and after each game, come two pages in turn for 500 frames each, until fire. A new page first dissolves the last one in about 40 frames.

## After a run

A window of 80x80 at 88, 48 shows the gorge with things 2 and 3: the player's script at 0x8E3B and the Coyote's at 0x8E60. When the Coyote's script ends, the view of the fall comes, with record n >> 1 in pass n, from 1 to 31. A pass is 3 frames.

## Sound

`src/audio/player.c` plays both formats, and has their details.

- **Tunes:** 0 the title, 1 "get ready", 2 the end. They play before and between the scenes, and not in play. Each has 3 parts: a list of pattern numbers at 0xC827, patterns of commands, and lists of values for volume, note and noise. The numbers after 0x30, 0x21 and 0x1B are notes in eighths of a semitone.
- **Effects:** 16 bytes: mixer, length, period, slide (wait, step), swing (wait, step), volume (wait, curve), noise (wait, curve). Three can play at a time, and a fourth takes the third place.

| Record | When |
|---|---|
| 0x6D55 | a peck |
| 0x6D65 | an item |
| 0x6D75 | every 16 pixels of walking |
| 0x6D95 | a jump |
| 0x6DA5 | a heap of good seed comes |
| 0x6DB5 | something bursts |

## Faults of the original

The enhancer has them too.

- The event list of scene 6 has one byte too many at 0x8B7A. The events after it never come.
- When all 10 places are taken, the rest of the event list is read from the wrong place.

## Not used

Tiles 2, 23, 32, 40, 56 and 70, the sprites `spare0` to `spare3` and `fall/spare1`, the effect `spare`, the entry 0x9D21 in the tables of pictures, 6 bytes of script at 0x8E35, and the bytes at 0x7DF2 and 0x7E60. The 7 bytes at 0xD359 are unknown, and nothing reads them.
