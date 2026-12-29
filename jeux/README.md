# Games and visualisers for the FM-1's screen

Each file of `src/` is a small program that the app puts on the FM-1: a game in ROUTE's place, a visualiser in PANTHERE's (HOME twice,
then SELECT goes from one to the other). At most 3,840 bytes each, in a flash sector of its own: the game at 0xFB000 (`OBJ_VIS`, backup
object 12), the visualiser at 0xE4000 (`OBJ_VIS2`, 13; the update's staging area takes it: the app puts the visualiser back after an update). All drawings and code
here are original and under the repository's licence (GPL-3.0).

`python3 tools/pkv.py jeux/src/snake.pk snake.bin` compiles one; `python3 tools/jeux.py jeux.json` all those of `liste.txt` for the app.

## The language

C-like: `var`, `int a[n]`, `byte b[n]` (2,048 bytes in all), `const`, `bytes t = 1,2;`, `words t = ...;`, `fn f(a, b) { }`, `if`, `for`,
`while`, `break`, `continue`, `return`. `fn start()` runs once, `fn draw()` for each picture (30 a second). `use "game";` brings `src/game.pk`.
Numbers are 32-bit integers; `sin`/`cos` take 1024 a turn and give -255..255, `mul(a, b)` is `a * b >> 8`; `min max abs sqrt rnd`.

The picture is 240 x 240 points of one byte, hue x 16 + light: 16 hues (`palette`), light 0 black, 11 the colour, 15 nearly white.
`cls rect line disc quad text num sprite grad glow fade grow pget pal` draw in it; it stays from one picture to the next. As it goes
to the screen, the grain of a gradient becomes the shades between, and the corners of slanted edges are softened.
`zoom(x, y, k)` draws what follows (not the texts nor the sprites) k / 256 larger about that point, until `zoom(0, 0, 0)`.
A table `bytes C = "1STEER", "GBRAKE", "TJUMP", "";` before `use "game";`, `"dials"`, `"look"` or `"intro"` names the controls (1..4 a knob, G the
left keys, D the right ones, T any): before a game, `card.pk` shows them over its picture, darkened; a visualiser shows itself at once. Steps that come back are written once by the compiler (`share`).
`use "dials";` gives a visualiser four named knobs (`p[0..3]`). `scratch(n)` holds the music as a record under the hand and moves it by n / 1024 of a
turn, back and forth; it is let go when no longer asked (n above 999: let go, the music at once).

From the music: `bar[0..31]` and `lvl[0..4]` (0..100), `flash[0..3]` (8 when a track's note starts, then down), `kick`, `snare` (255, then down),
`wave[0..511]`, `beat` (1/256 of a beat), `bpm`, `playing`. From the hand: `knob[0..3]` (turned since the last picture), `keys`, `hit`. `dt`: ms.

The machine is `firmware/src/vis_vm.c`: no pointer, every address kept inside the program's own memory, a limit of work for each picture
(then it is stopped and ROUTE shows). `tests/vis_vm_test.c` runs them all, and broken ones.

## The owner's look

`boot/` holds the boot screens one can choose in the app's Style page: `l_*.pk` the logos, `image.pk` the owner's own picture, and the visualisers of `src/`
with the title over them (`tools/boot.py`, their music made up by `boot/title.pk`). With one of the letters of `tools/gen_look.py`, the colours and the corners,
they make the look (`look_t` in `firmware/src/gfx.c`): backup object 14, one flash sector at 0xE3000 (`OBJ_LOOK`), 3,584 bytes at most whatever is chosen,
read where it is. An update takes that sector: the app puts the look back.

A game says the score to beat: `const GOAL = 100;` before `use "game";`. The app takes any program of this format from a file (Jeux, Importer un fichier): the game or the visual that `pkv.py` made.
