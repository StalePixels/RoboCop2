# Map of the original

RoboCop 2, Ocean 1990, for a 128K Spectrum. Addresses are hexadecimal, as in memory when the game runs. `bN` is bank N at C000.

## The disk

An extended DSK with 40 tracks. Track 0 has the boot sector and a Speedlock loader, which is scrambled and protects only itself. Tracks 1 to 20 have one sector of 6144 bytes each, and the data is plain. The data of track `t` starts at 5376 + (t - 1) x 6400. Joined, the tracks are one stream:

| Stream | Bytes | To |
|---|---|---|
| 00000 | 4000 | bank 5, 4000. The first 6912 bytes are the loading screen |
| 04000 | 4000 | bank 2, 8000 |
| 08000 | 1200 | bank 0, C000 |
| 09200 | 4000 | bank 1 |
| 0D200 | 4000 | bank 3 |
| 11200 | 4000 | bank 4 |
| 15200 | 4000 | bank 6 |
| 19200 | 4000 | bank 7 |
| 1D200 | E00 | not loaded |

Tracks 21 to 39 have parts of other games, left from an earlier use of the disk. RoboCop 2 does not read them.

The loader leaves zeros at B800 to B822 when it moves the data. That is in the routine that gives a pick-up (B7FD to B82A), so with this disk the three weapons and the minus sign give no weapon, and they and the energy pick-up fill the energy. The code on the disk is complete. The new game does what that code says: the weapons work.

The start is 8800. It moves 4D8 bytes from 882F to 5B00 and 7E0 bytes from CA00 to F780, and then goes to the menu at 6A4D. `tools/map/orig.py` gives the memory.

## The stages

The stage number is at A8D3.

| Stage | Kind | Code | Time |
|---|---|---|---|
| 0 | platform, the River Rouge plant | set-up 6C60 | 9:59 |
| 1 | puzzle, rounds 0 to 3 | b3 CBB0 | 2:30 |
| 2 | shooting range | b3 CBB6 | 1:00 |
| 3 | platform, the Tokugawa brewery | set-up 6CD8 | 9:59 |
| 4 | puzzle, rounds 4 to 7 | b3 CBB3 | 3:00 |
| 5 | shooting range | b3 CBB9 | 1:00 |
| 6 | platform, the Civic Centrum | set-up 6D71 | 9:59 |

The times are minutes and seconds, three characters each at 9C89. After stage 6 the ending plays, then the score table. A lost life takes the stage from its last safe place (A8C0, set at doors, conveyors and lifts). Three lives. `A8CF` counts the continues, and the player gets one more for each puzzle that is solved.

## Time and random numbers

A platform pass takes 3 frames of 1/50 s. The clock takes 1 from the time after 17 passes (A8D8 starts at 11). Anything that says "pass" here is one turn of the loop at B541. The clock counts minutes and seconds: 0:00 ends the life or the stage.

The random numbers come from the R register, except A0D0, a shift register of 32 bits at A0F1 XORed with R. The new game needs its own source in place of R.

## Pictures

### Sprites

The table is at b4 C000, 4 bytes for each code: address, height, width in bytes. Bit 7 of the width: the picture faces left as it is stored. Codes below 38 have their pixels in b1, the others in b4. Rows are bottom first, and each 8 pixels are an AND byte and an OR byte. A mirrored sprite goes through a table that reverses bits.

Codes 00 to 87 come in sets of 4 frames, and codes 88 to C3 are one picture at 0, 2, 4 and 6 pixels to the right.

| Codes | What |
|---|---|
| 00-07 | the player's legs, walking |
| 08-14 | the player's top and legs in other poses: 08 shoot ahead, 09 up, 0A-0C, 0D crouch, 0E, 0F stand on a lift, 10, 11, 12-14 |
| 15-17 | the player falls down |
| 18-27 | the last boss, on tracks: 18 gun in, 1C gun out, 20, 24 |
| 28-37 | the last boss, top and legs |
| 38-47 | legs of gunmen |
| 48-57, 5C-67, 6C-73 | bodies of gunmen |
| 58-5B | a bullet. 58 is also the player's shot |
| 68-6A, 78-7A | men who fall |
| 74-77 | a man with a bazooka, one piece |
| 7C-83 | a floating thing |
| 84-87 | a mine |
| 88-8B, 8C-93 | a flying bar, level and upright |
| 94-BF | the pick-ups, 4 each: 94 energy, 98 minus, 9C T, A0 H, A4 S, A8 thermograph, AC controls, B0 R, B4 clock, B8 shield, BC unknown |
| C0-C3 | a rocket |
| C4-C6 | an explosion, large to small |

6B and 7B have no picture.

### Tiles and maps

Three sets of 80 tiles, 16x16, plain, top row first, 32 bytes each: stage 0 at b0 C000, stage 3 at b6 C000, stage 6 at b6 CA00.

A map goes from b6 to E800 when the stage starts. It is in columns from the top down. A byte is a tile number times 2.

| Stage | At | Bytes | Column | Columns | Level B |
|---|---|---|---|---|---|
| 0 | b6 D40C | DC0 | 20 | 110 | +10 |
| 3 | b6 E1CC | EA0 | 30 | 78 | +18 |
| 6 | b6 F06C | F80 | 40 | 62 | +20 |

Each column has two levels, one above the other, and A8DA is the offset of the one in use. A door changes it. The table of the maps is at b6 D400.

The play area is 224x128 at the third column of the screen. It has one colour for each stage and level (5BC5): 45, 45, 07 for level A and 44, 46, 07 for level B.

The camera is A90D across, in units of 2 pixels, and A90B down, in pixels. The tile at the top left is column A90D / 8, row A90B / 16.

Tiles that change by themselves: in stage 0, the three cells at F160 are a beam that kills. Each pass takes the next 3 bytes of the 16 rows at 92C6. Also in stage 0, one tile has a new shape on each fourth pass, from the tables at FBE4. In stage 3 a gate opens tile by tile (B649), and tile 4B goes between 4E and 4F. In stage 6 the 19 map bytes from 5B8F on count from 98 to 9E by 2, on every second pass. Lamps change single pixels at random times (B703, B768).

### The puzzle, b3

A field of 11 by 8 cells of 16x16, at CB00 in play. The start of each round is a list of 88 bytes, by the pointers at CE7C, and the number of goals and the time of each round are 2 bytes at CE8C. The tiles are at C000, 32 bytes each, and the value of a cell is its tile. A value 0 is the round's goal, 1 is a trap, 2 to 11 are floor, and 12 or more is a wall.

To the right is a frame of 10 columns at D29C, for x 176, y 0: 8 full rows, 64 rows of the left column, 64 of the right one, and then 56 full rows. All of it has the colour 45, and from y 80 on the colours are the 60 bytes at D59C. In it are the face, 64x64, CE9C or D09C, and the time at x 208, y 96. The time takes colours 0 to 7 in turn, a new one on every second pass. The lamp of the round (address of its attribute at D947) goes from colour 1 to 7 and back. The traps change between 42 and 02, and the four cells at 59F8 and 59FC change their bit 0, each time as many passes have gone by as there is time left.

A pass shows one row of the face, a row of noise under it, and a white line under that. The row goes through 8 bytes that say which columns he remembers. They turn right by one bit and left by one byte with each row, and start again from the goals that are reached at the top.

### The shooting range, b3

A map of 16 by 8 tiles at E7E4, tiles of 32 bytes at DFC4, colours at FD4B (512 bytes). The pictures of the targets are at F254, 22 entries of address, height, width in bytes. 0 to 15 are plain, 16 to 21 have a mask, and all have the bottom row first. The order that they appear in is at F2AC, 52 entries of kind, x, y, dx.

Three places of the street move. The cell E83C changes between tiles 9 and A, at random. E82C runs through B to E, at random times. E861 and the cell after it are a board that turns: tiles 39 to 40, two further on each third pass.

A shot is a box around the aim. It starts 13 columns wide and 104 rows high (F640, F641), and loses 2 and 16 for each pass. While no shot is under way, a label of 64x8 at F491, masked, blinks at x 8, y 116.

### Other pictures

| At | What |
|---|---|
| b1 F7E9 | 64x64, then 64 colours: the officer's face, on the message screen |
| b1 FA29 | 120x64, then 120 colours: the badge of the message screen |
| b1 F289 | 128x24: ROBOCOP 2, the heading of the menu |
| 8000 | 256x64: the panel, which A145 scrolls in from below |
| b7 D000, E000, F000 | 256x128 each: the scenes of game over, of the start of a stage, and of a lost life. Row `y` is at (y and 15) x 256 + (y / 16) x 32 |
| 5CA0, 5CC0 | the borders at the left and right of the play area, 16x16, repeated |
| 5B71 | the head of a life, 16x15 |

## The panel

The panel is at rows 128 to 191 of every screen but the menu, the scores and the text GAME OVER. The time in it is that of the stage, in the puzzle and the range too. In the last minute it is red and black in turn, one pass each, in the platform stages and the puzzle. It goes to 0:00 before a report. The places are in pixels.

| What | Place | How |
|---|---|---|
| time | x 112, 128, 136, y 144 | the font, each row twice |
| score | x 168, y 160 | 8 digits |
| weapons T and S | x 40 and 64, y 145 | 2 digits each, A8E0 and A8E2 |
| arrests | x 40, y 160 | 2 digits |
| lives | x 176, y 136 | up to 3 heads from 5B71, 16x15 |

At the top left of the play area are two lights, 8x8, at x 24 and 96, y 7, with 5 pictures of masked bytes at 9908. Between them, at x 40, is a label of 48x8 that blinks: 9A6A when a hostage is near, 9958 while the thermograph works.

The energy bar is in the play area, at x 176, y 5: a frame of 48x14 at FE2A, masked, the last row first. In it are 32 pixels for 32 points, 8 each in red, yellow, bright yellow and white. The font is at 5E00, 8 bytes for each character from the space on. The borders are 16x16 each, at 5CA0 and 5CC0.

## The platform engine

### Objects

32 bytes each: the player's legs at A600 and body at A620, 6 shots of the player at A640, 12 places from A700 (shots of the enemies), then 3 enemies of 64 bytes at A7C0 with legs first and then the body, and a pick-up at A880. An object with FF as its code is not there.

| Offset | Meaning |
|---|---|
| 0 | sprite code of frame 0 |
| 1, 2 | x in pixels / 2, y of its bottom row |
| 3 | dx for each pass |
| 5 | frame |
| 6 | 80 when it faces left |
| 8 | the state. Not 0: it dies |
| 0A, 0C | the routine that moves it, and the one when it is hit |
| 0E-15 | from the type: code when it dies, dy of a shot, ranges |
| 13 | hits left |
| 17 | not 0: worth an arrest |
| 1C | a counter of the routine |

### Enemies

The types are at FCC9, 15 bytes each: code of the legs, of the body, code when hit, dy of the legs, hits, x of a shot to the left and to the right, dy of the shot, dy2, dx of the shot, code of the shot, and the two routines.

| Type | Codes | Hits | Moves by |
|---|---|---|---|
| 0, 1, 2 | gunmen, 38 5C, 38 60, 38 64 | 1 | patrol, turns at walls and edges |
| 3 | 38 6C | 1 | the same |
| 4 | 38 70, rifle | 1 | the same |
| 5 | 74, bazooka | 2 | stands, shoots a rocket |
| 6, 7 | floating, 48 7C and 48 80 | 3, 4 | flies |
| 8 | 84, a mine | 100 | stands, or goes on the floor |
| 9 | 88, a bar | 1 | flies across, then follows down |
| 10 | 28 18, the last boss | 64 | its own list of actions |

The places where they appear are lists of 6 bytes: stage 0 at 7185, 58 hex entries; stage 3 at 7395, 12 hex; stage 6 at 7401, 2. An entry is: used, level, column (the camera's x / 4), row (its y / 2), movement x 2, type. Every second one goes at double speed. An entry works once, when its column and row are exactly the ones that come into view, and a stage's start clears the first byte. In stage 6 the game also makes entries itself from the table at A2AF, or A2CF and A2E1 at the ends, 8 or 16 choices at random.

A movement is 7 bytes at 98D4 and FC54: x, y, dx, routine and the numbers of the shots.

A patrol turns when the tile ahead is a wall, or when the tile below it is not floor. A shooter that is within 20 (hex) of the player stops for 18 passes. When the counter is over 0C it shoots, on one pass of four, if one of six places is free. Its next steps go backwards.

### The player

| Rule | Number |
|---|---|
| walk | 1 unit of x for each pass, 8 frames |
| jump | 15 (hex) passes, dy from the 21 words at FC2A: up 2 on 10 passes, then down |
| fall | starts at 1 and adds 1 for each pass, 8 at most |
| land | a crouch of 5 passes |
| energy | 20 at the start, A8D1 |
| hit by a shot | -1. A rocket (C0), a mine (84) or a bar (88) -3 and it explodes |
| hit by a bullet 58 | -3, and it is gone |
| touch of a bar in stage 3 | -2, and the controls change for FA passes |
| punch | fire next to a wall that can break, or an enemy, 6 passes |
| shot | 6 units a pass, in 8 directions, 3 at a time, or 6 with the pick-up |
| pick-up | falls 2 for each pass, one for each A0 passes (50 with the last boss), in the order of the table at A0B0 |

The rows of numbers for each stage are at FB75, FB9A and FBBF, 25 bytes hex: 0 first floor tile, 2 the ladder or lift, 3 and 4 the range of tiles that are walls (from 3, below 4), 5 the door, 6 and 7 the handrail, 8 the level offset, 9 to C the steps to the tile on the left and right, D the tile that kills, E a one-way switch, F to 14 the tiles of platforms that break, 15 to 18 the conveyors, 19 the controls trap, 1A to 1C the targets of shots, 1D to 21 the walls that thermograph shows.

A tile that a punch breaks is in a list of 3 bytes: tile and routine. Stage 0 at 7A25, 10 entries; stage 3 at 7A43, 5; stage 6 at 7A52, 1.

Points: a gunman 7500, a target 500 to 10000, an arrest 50000. The digits in the listing are BCD, and the score shows 8 digits.

### Switches

A shot at a switch tile runs a routine by the place of the switch. A shot at a switch that is off (row byte 1A) looks in the list at BBCF and adds 2 to the tile. At one that is on (1B) it looks in the list at BC51 and takes 2 away. Each list has 14 entries of address and routine. A shot at tile 1C destroys the target of the stage. Some open the lifts for a time, some switch the lethal tiles off, some take the walls away. In stage 3, eight switches set bits of A911, and the gate opens when the right ones are down.

In stage 6 each lift asks for the missing number of a series first (6E16). The series are 7 bytes each at 9ACA, by the height of the camera / 64: solved, colour, four BCD numbers, and the answer. A wrong answer sounds an alarm and the player can try again.

### Moving things in stage 3

Their pictures are in b1, masked, the last row first: a hook with its rope at F5E9 (16x32), a mine at F409 (16x10), its explosion at F4A9 (32x10). Each has 4 copies, as the sprites have. A hook shows as many rows as its rope is out, from its tip up.

4 hooks at 78E0 and 21 falling mines at 7914, 13 bytes each: x, y, frame, speed. The lifts are 64 wide and turn at their ends. A mine goes 2 pixels down for each pass, slower at the start, and explodes on the floor.

### The last boss

It walks to the player by one of seven actions, 94E8, chosen at random from those that the state allows: stand and shoot (7DE3), go to him (7E36), push (7EC6), wait (7F6D), and three that choose again. When its 64 hits are gone it falls through the floor, the hole is tile 7E above, 80 and 82, and it goes on one floor below. At the bottom, x 180, it explodes for 80 passes and the ending plays.

## The puzzle

Rows and columns of the field turn when the player holds fire and presses a direction. The cursor is at FF4B, moves 16 pixels for each step, and cannot go onto a wall. Each press moves it one step. A cell burns behind him and gives 500 points. A cell of 0 is a goal and gives 50000 points. With all goals of the round he gets 2000 more and the next round. When the cell is 1 the round starts again. The time of the round goes down by 1 for each 25 passes. After four rounds the stage is won: 20 x 5000 points, a life and a continue. When the time is over the stage ends, and the message is another.

## The shooting range

5 targets at most, one more after each 14 passes. Of the first 16 kinds, bit 1 says that it is a civilian. The aim moves by 8 pixels across and 8 down. A shot hits when the aim is in the target, the target is up, and no shot is under way. The result shows shots, enemies hit, civilians hit and the rating: 10000 / (100 x all / enemies hit), where all is 2 x civilians hit + enemies that came + misses / 2. An enemy gives 8000 points. A rating below 50 makes only every second hit count in the later stages. The words are at F831, 10 letters each, one for each 17 points.

## Menu, scores, messages

Keys 1 to 4 in the menu start a game with these controls: the keys as defined, Sinclair, cursor, Kempston. 5 asks for the six keys. 6 shows the scores, and so do 1000 frames with no key. The controls are at 5B00: 6 pairs of port and mask for up, down, left, right, fire and pause, and then 5 pairs for each of the other three.

When the six keys are defined as those at 9099, G, T and I together end a stage.

The score table is at 6507: 16 rows of a name (8) and a score (4, BCD).

A message before each stage has its orders, by the pointers at 96ED. After it comes the scene at E000. At the end of a stage the scene at F000 shows, with 50 x 5000 points when the stage was done, and then a report by the pointers at 96DF. When a puzzle was not done, the report is 604D or 60F8, with no points. A game that is lost shows the scene at D000, and asks to continue while there are continues: ten digits, 50 frames each. The digits roll by, one row for each of the first 8 frames.

The report has the score at x 192, y 24 and the arrests at x 192, y 32. The heading from b1 F289 is at x 64, y 2 of the question to continue, GAME OVER, the result of the range, the ending, and the messages of the lifts and of the thermograph. The borders of the play area stay for the messages in a stage. The text of a report and of orders comes one letter each 2 frames.

A lift asks with a row of 7 bytes from 9ACA on: 1 when it is open, the place of the first number, four numbers in BCD (FF is the one to find), and the answer, not in BCD. A number of two digits takes 3 columns, and one digit takes 2.

## Texts

The routine at 9540 prints them with the font at 5E00. A text has these codes: 0 colour, 1 columns to the right, 2 column and row (in pixels), 3 in the middle of the line, 4 height, 5 next line, 6 clear the screen, 7 nothing that shows, 8 frames for each letter. The last letter has bit 7, and FF ends a text too.

## Sound

In b7. C000: tune A. C0D2: 1/50 s. C1A3: silence. C71B: effect A.

Tunes: C976, 7 bytes each, tempo and one address for each of three channels. 0 plays in the menu and at the ending, 1 when the game is lost, 2 with the scores after a game, 3 at the end of a stage, 4 before a stage. There is no tune in play. A voice's list of patterns: a number to 7F is a pattern of the table at C999, FF takes a transposition, FE repeats what follows, FC jumps, FD starts again. In a pattern, a byte to 7F is a note, B0 to DF choose an arpeggio (offsets at C555), E0 and more an envelope (pointers at C5BD, with its rate in the byte before it), and 80 to 93 are commands: 80 silence, 81 to 83 and 88 vibrato, 84 slide, 85 and 86 bend, 87 next pattern, 89 transpose all, 8A to 8C tone and noise, 8D drum, 8E end, 8F hold, 90 and 91 click, 92 and 93 the length of notes. The periods of the notes are at C495.

Effects: 16 of 17 bytes at C834, by the pointers at C814. Bytes: steps in all, steps of a part, tone A and tone C (2 each), register 12, a mask for the mixer, slide A and slide C (2 each), the ways of both, repeats, random or not, register 13. An effect sounds on A and C with the chip's envelope and noise. In the original the tune goes on in B only.

| Effect | When |
|---|---|
| 0, 1, 2 | the player's shot, 3 or 6 |
| 1 | an enemy shoots |
| 4 | a punch |
| 5 | an enemy is hit |
| 6 | a step |
| 7 | a conveyor |
| 8 | the last explosions |
| 0A | a pick-up |
| 0C | a turn of the controls |
| 0E, 0F | the picture closes and opens at a door |
