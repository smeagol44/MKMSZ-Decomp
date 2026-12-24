# Entropy I: the Randomizer and imported fighters

Absolute Zero now has the [MKMSZ-Randomizer](https://github.com/smeagol44/MKMSZ-Randomizer)
as a module of its own: seeded runs over eight open stages, and four fighters
from the owner's Mortal Kombat Trilogy image, with their moves. The functional
reference is that repository at `6c86468`, its Python patcher and its Wiki. The
Lua version was not used. The branch began at `85b811e` (Atlas III).

[How to play it](../../../absolute-zero/RUN.md#randomizer) ·
[working notes](entropy1-continuation.md)

## How it works

**One seam in the game.** [game/extension.h](../../../absolute-zero/game/extension.h)
lets a module give a stage another image to load from, guarded patches of single
words, hooks and state that belongs to the run. The snapshot that the lift
comparison takes includes that state. Without a module, nothing in it runs.

**No patched ROM.** The reference writes MIPS into a new ROM. Here the features
are C on the host that the hooks call, so inventory boxes, persistence, messages
and the minimap need no room in the console's memory. The module copies the
owner's image in memory, moves pickups in the copy, and the game's own loader
reads it. Nothing of it reaches a disk or a package.

**Recovered code stays native.** A hook at a function's start gets the first say
and the lifted code runs on. Only a function whose code changes, or that has a
hook in its middle, goes to the interpreter (`MachineHost.replaced`).

**A fighter is a recipe.** [recipe.py](../../../absolute-zero/randomizer/fighters/recipe.py)
runs the reference once, on a developer's machine, and writes down where each
byte of its result comes from. The `.inc` files say what to copy, unpack, convert
and pack again. They hold offsets, sizes, script words and the reference's own
move code, compiled. The tool stops at any run of bytes that is in one of the two
games. [fighter.c](../../../absolute-zero/randomizer/fighter.c) and its helpers
follow the recipe when a stage opens, in about a tenth of a second.

| Part | File in `absolute-zero/randomizer/` |
|---|---|
| Places, requirements, stages | `world.c` |
| Seeds, solver, power order, enemies | `plan.c` |
| Changes to the private image | `image.c` |
| A run in play: pickups, boxes, keys, powers, lives, saving | `run.c` |
| Other controls | `moves.c` |
| Outfits | `outfit.c` |
| Choices and files | `choices.c`, `desk.c` |
| Menus | `hub.c`, `hub_draw.cpp` |
| Boxes, minimap, messages in play | `hud.c`, `map.c`, `hud_draw.cpp` |
| The Trilogy image | `donor.c` |
| Fighters | `fighter.c`, `body.c`, `compact.c`, `icons.c`, `fighters/` |
| "Toasty!" and voices | `toasty.c`, `voice.c` |

## Feature parity

| Feature of the reference | Here |
|---|---|
| Seeded layout of 84 pickups and Temple's map | Same layout for the same seed and options |
| Rewards for clearing a stage | Yes |
| Solver: everything, or only the end, in reach | Yes |
| Nine powers as pickups, shuffled order | Yes |
| Powers needed for the end of Fortress: stock, a number, by seed | Yes |
| Shuffled enemies | Yes, same choice for the same seed |
| Safe stage selection, stages in any order | A stage map in the menus |
| Pickups stay taken, keys kept for every stage | Yes, and across launches |
| Four boxes of ten, switched in the menu | Yes. Switched from the inventory |
| Rewards without room | Kept and handed over when there is room |
| Faster ice from Mana sparks | Yes |
| Health carried over; difficulty, lives, continues | Yes |
| Run ends, new run | Yes. A new run keeps a copy of the last one |
| Outfits: six colors, by seed, rainbow, any hue | Yes, also for imported fighters |
| Automatic turning, one attack button, simple special moves, jump on the kicks, automatic running | Yes. Special moves and jump for Sub-Zero only, as in the reference |
| Minimap with items, keys, enemies | Yes, beside the picture |
| Sektor, Reptile, Rayden, Cyber Smoke | Yes: body, sounds, icons, help texts and every move |
| Fighter without the Randomizer | **Play the story**, with its own save |
| "Toasty!" | Yes, same hits, odds and timing |
| Voices of Temple's opening | Yes, same voice for the same seed |
| `.z64`, `.v64`, `.n64` | For the Trilogy image. The game's own image still has to be `.z64` |
| Spoiler list, all keys, all powers | Yes |
| Boot screen name, jokes, edition name, logo skip, no save prompt on arrival | Not needed: the application has its own menus and opens the stage itself |
| Audio queue fix | Not needed: the console's two-slot output queue isn't part of the native sound path |
| Web page and command line that write a ROM | Not a goal |
| Cryo Overdrive (`Experimental/`, a proof) | Not done |

Only here: messages that name a find and the stage a key belongs to, counts of
what is in reach on the stage map, a choice of whether a cleared stage leads back
to the map or on, and Temple's opening as an option.

One thing differs on purpose. Under simple special moves the slide and Super
Slide check the conditions themselves, because the game's recognizers insist on
their own buttons. The reference calls the recognizers.

## Verification

Private runs used the owner's two images, read-only, on Linux with software
Vulkan. No media is in Git.

**The normal game is unchanged.**

| Check | Result |
|---|---|
| Digests of the campaign (37,376 ticks), Temple, solo, duel, live Temple | `7dc16d36`, `b1087c80`, `f33831c0`, `6d82f43a`, `2c02fb00`, as before |
| `lift_compare`, strict, Temple tape | 2,365 functions, 261,259 calls compared, 0 mismatches |
| `lift_compare`, strict, campaign tape | 2,365 functions, 5,576,706 calls compared, 0 mismatches |
| `lockstep`, campaign and Earth route | 37,376 and 4,000 steps, 0 differing |
| `campaign_paths`, `stage_paths` | pass |
| CTest | 24 of 24 |

**The Randomizer does what the reference does.**

| Check | Result |
|---|---|
| Layouts, required powers, power order, enemies, seed hues, voices against values from the reference | equal, in CTest without media |
| Changed images of eight stages for seeds 0 to 7 | equal |
| Images of all four fighters | equal in every byte |
| "Toasty!" sound with each of the 11 voices | equal in every byte |
| Runs that take every pickup of every stage (`randomizer_sweep`) | 0 failures |

**It holds up in play.** These runs look for stops, unproven frames and
interpreter faults, not for balance.

| Check | Result |
|---|---|
| Five fighters in eight stages, random moves, 320 runs of 6,000 steps | no stop |
| The same with random rules, controls and outfits, 240 runs of 3,000 or 4,000 steps | no stop |
| Every special move of the four fighters | seen working. Those that strike were seen hitting an enemy, except Reptile's slow force ball |
| In the application: new run, stage map, pickups and messages, stage clear, continue, game over, spoiler list, story with a fighter, inventory and powers page | work |

For the pickups, the stage clear and the air grab the player was put into place
by a debugging aid. The code that ran from there is the game's.

The random runs print one notice, also with Sub-Zero: the Continue panel keeps a
register whose place the lifter's layout run never reached
(`continue_panel_run.s57`).

## Limits

* No whole run from the first pickup to the end of Fortress has been played by
  hand. The solver and the sweep say it can be done.
* No sound device, gamepad, GPU or Steam Deck was used. Sounds are checked by
  their bytes and by the sound engine's counters, not by ear.
* **Wind**: the health and ice bars are filled about 17 pixels too high, and part
  of the background is missing. The normal game on this main branch does the
  same: the renderer divides by a fixed zoom, and Wind changes the focal length
  at `800BF304`. Aurora VI fixes it in its renderer (`8d590e1c`).
* The fighters' moves are the reference's compiled MIPS code in the interpreter.
  C versions would be readable and faster.
* A run's stage starts again when it is entered. Enemies come back, pickups
  don't, as in the reference.

## For the integration with Aurora VI

The Randomizer works without that branch. It adds one line to the main menu
(`ITEM_RANDOMIZER`), one screen (`SCREEN_HUB`), and to `play.c` a source that
opens the stage, sees each step and gives a picture (`PlaySource`). Expect
conflicts in `app/{frontend,shell,play,draw}`. All of them are additions.

* A new menu needs `Hub` from `hub.h` and what `serve()` in `shell.c` does with
  its requests. Neither knows about drawing.
* The display in play uses the black sides of the 4:3 picture. A wide picture
  has to leave room or draw `RunPicture` in its own way.
* Extra texture slot: `TOASTY` in `app/draw.h`.

## Next

1. Play whole runs, with sound and a gamepad, on a Steam Deck too.
2. Write the fighters' moves in C and drop the compiled code.
3. Cryo Overdrive.
