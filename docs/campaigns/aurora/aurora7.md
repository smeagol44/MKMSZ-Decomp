# Aurora VII · Crystal clear

[Play and options](../../../absolute-zero/RUN.md) · [Build and reproduce](../../../absolute-zero/README.md) · [Aurora VI](aurora6.md)

Two things of Absolute Zero did not belong to the game it runs. Its picture was
sharp and its words were still bitmaps of 7 to 11 rows. And its menus looked like a
program of today. This campaign draws the game's words in the full resolution of
the window, and rebuilds the menus from what the original's own menus are made
of. The simulation is untouched: the four reference digests are those of
Aurora VI.

## The game's words

**Video, Game text** has three ways to draw them.

| Choice | What it does |
|---|---|
| *Original* | the bitmaps, as before. Part of the *Original* picture |
| *Enhanced*, the default | outlines in the places, sizes, colors and shadows of the bitmaps |
| *Accessible* | one typeface made for low vision, in brighter colors with a dark border, in the game and in the menus |

### How it works

The game has eight sets of letters in three packages, for five typefaces, with
393 pictures in all.
[letters.c](../../../absolute-zero/game/letters.c) reads them from the player's
image when the program starts, and measures of each letter where its ink begins
and ends. The blended pixels at the border say where inside of a pixel that is.

A word is no word by the time it is drawn. It is a row of rectangles in the draw
queue, each with a texture slot. When a rectangle shows a slot of a known letter,
**and the slot still holds exactly that bitmap**, the presentation puts a picture
of the outline in its place: same position, order in the queue, color, fade and
shadow. Anything else stays what it was. Text of the game therefore needs no list
of screens or messages, and none was made: status display, inventory, prompts,
stage names, story, passwords, menus, ending and credits all come through there.

[Lettering](../../../byward/include/byward/lettering.h) in the engine makes the
pictures for the exact number of pixels that a letter covers, so there is no size
at which they blur. Text is drawn over the coarser picture when *Resolution* is
below that of the window.

### The typefaces

The bitmaps are too small to trace: a capital has 7 to 11 rows. Each typeface is
instead an open font close to the original's design, and every single letter is
stretched to the measured width and height of its bitmap. So the proportions and
the spacing are the original's. The shapes between are those of the font.

| Name | In the original | Font |
|---|---|---|
| `roman` | titles, stage names, credits | Cinzel |
| `italic` | menus, lives | Open Sans, extra bold italic |
| `block` | inventory and messages | Chakra Petch Bold |
| `plain` | prompts and captions in a stage | Chakra Petch SemiBold |
| `story` | the pages between stages | Kreon |
| `clear` | *Accessible* | Atkinson Hyperlegible Next |

All are under the SIL Open Font License.
[make.py](../../../absolute-zero/assets/fonts/make.py) makes them again: it takes
each source by address and SHA-256, one weight of it, cuts it to Latin letters and
gives it another name, as the license asks. The license text of each lies beside
it as `<name>-OFL.txt`, and every package has it in `licenses/`. The menus use the
same six.

### Other fonts and other languages

A file `fonts/roman.ttf` or `.otf` in the
[data folder](../../../absolute-zero/RUN.md#save-and-continue) replaces a
typeface, and so on for each name in the table. A damaged file is ignored. A
letter that the font doesn't have stays a bitmap in the game.

There is no translation yet. What a later one can build on: the fonts have the
letters of Western and Central European languages, `Letter` takes any UTF-8 word
instead of one letter, and *CHECK POINT*, which is one picture in the original,
already goes that way. What it needs is a step that recognizes whole lines, since
a translated line has another length.

## The menus

The original's menus are blue stone with a carved emblem, silver-blue Roman
capitals, slanted bold rows, yellow for what is chosen, parchment for
explanations and a medallion that turns. Nothing glides. Those are the parts of
[style.h](../../../absolute-zero/app/style.h), and every screen is made of them.

- **Materials.** [decor.c](../../../absolute-zero/app/decor.c) computes stone and
  parchment. The emblem in the wall and the medallion come out of the player's
  own image when the program starts, which takes a third of a second. **Without an
  image the wall is bare**, and neither the packages nor this repository hold
  anything of the game.
- **Selection.** It jumps to the next row at once. A choice blinks for 0.13
  seconds, then the next screen is there. Fades have four steps instead of a curve.
- **Sound.** Moving and choosing play the two sounds of the original's menus,
  made by the engine's synthesizer from the player's image
  ([chime.c](../../../absolute-zero/app/chime.c)). They follow the volume settings.
- **The Randomizer** has the same rows, frames and lettering in its screens, its
  stage choice and in what a run shows beside the stage.
- **What stayed.** Every screen, row and function, where they are in the tree of
  the menus, keyboard, mouse and gamepad, the official marks unmodified and
  the Byward Engine splash. Saves are untouched. A settings file from before
  *Game text* that asked for the *Original* picture gets the original text with it.

## Verification

Private runs used the owner's image, read-only. Nothing from it is in Git.

| Check | Result |
|---|---|
| CTest with GCC on Linux, on main with SOUL III | 31 of 31 |
| `--campaign`, `--temple`, `--duel`, `--solo` with `--verify` | `7dc16d36` with 0 mismatches, `b1087c80`, `6d82f43a`, `f33831c0`, as before |
| [lettering](../../../byward/tests/lettering.c), new | a font made inside the test: every pixel of a letter where its box says, border, shadow, missing letters, cut and foreign files |
| [scene](../../../byward/tests/scene.cpp), [wess_audio](../../../byward/tests/wess_audio.c), [frontend](../../../absolute-zero/tests/frontend.c), extended | text at window lines over a coarser picture, a rendered effect, materials without an image, all typefaces, a player's own font, the sound of each step |
| [text_looks](../../../absolute-zero/tests/text_looks.c), new, private | all eight stages on random input with inventory and prompts, the ending and the credits: 10,026 pictures in all three kinds of text. Every quad that isn't a letter is the same, down to its texels and its place in the order, also the 17,020 letters with something drawn over them. The 677,106 compared letters of the two new kinds keep colors, fade and blending, and lie within half a pixel of the window. Guest memory is unchanged |
| *Original* text against the build before this branch | 22 captured pictures of stages, inventory, loading, story and credits are equal in every pixel |
| Installed program, [window.py](../../../absolute-zero/tests/window.py) | the whole tour of 36 menu pictures in 16:9 and 4:3, with the game's lettering and the clear one, on software Vulkan |
| Live program under X11 with keys | menus, start of the story, pause, options and back. Recorded sound: one effect for each step |
| Menus with and without an image, in *Accessible* | looked at in 640 x 360, 1024 x 768, 1280 x 720, 1280 x 800, 1920 x 1080 and 3440 x 1440 |
| Game in all three text modes | status display, inventory, loading screens, story pages and credits, looked at up to 2560 x 1440 |
| `src/`, `asm/`, `config/` | no change |

`--menu-tour FOLDER --rom FILE` writes a picture of every menu with the materials
of an image, `--size WIDTHxHEIGHT` in another size.

## Limits

* With a *Resolution* below the window's, whatever is drawn after the first letter
  of a picture has the window's lines too. That keeps it over the letters, but a
  panel or symbol there is finer than the stage behind it.
* The *x* beside the number of lives and all other symbols are part of larger
  pictures and stay pixels.
* *CHECK POINT* is recognized in the image's data. It was not seen in play.
* The menus were drawn by a software renderer. Nobody has yet tried this version
  with a real GPU, a sound device, a gamepad or on a Steam Deck.
* The sounds need an image. Without one, the menus are silent.
