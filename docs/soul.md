# SOUL: characters as data

SOUL, the Scriptable Object & Unit Loader, loads fighters from packages on disk.
A package holds a character's definitions, pictures, colors, sounds, commands and
moves in open formats. Adding or changing one needs a text editor and a paint
program, not a compiler. [SOUL I](campaigns/soul/soul1.md) reports how it was made
and checked, [SOUL II](campaigns/soul/soul2.md) how it learned the rest of the
Trilogy's fighters, and [SOUL III](campaigns/soul/soul3.md) how they stand, climb and
are kept up to date. [All of them with their moves](soul-characters.md).

* [Install and play](#install-and-play)
* [Make a character](#make-a-character)
* [The package](#the-package)
* [Definitions](#definitions)
* [Move programs](#move-programs)
* [Limits](#limits)
* [In the code](#in-the-code)

## Install and play

Open **Extras** in the main menu, then **S.O.U.L.**

| Row | What it does |
|---|---|
| Import character, From ROM | Takes your own Mortal Kombat Trilogy image (N64, USA, Rev. 2; `.z64`, `.v64` or `.n64`). |
| Import character, From package | Takes a `.soul` file. Dropping either on the window does the same while one of these screens is open. |
| Manage characters | Everybody who is installed, with portrait, moves and commands. A damaged package shows its first mistake with file and line. Choosing one leads to **Import again** and **Delete**. |
| Update characters | Only there if an older version imported some of them. Imports those again. |
| Add an example | In that list. Writes *Ember*, a complete character to play and to change. It needs no other game. |
| Open their folder | In that list. Shows where packages lie: `characters/` in the application's data folder. |

Everybody who is installed can play in both modes. Who plays is chosen under **Play**,
in **Story** and in **Randomizer**, under **Character**. If the chosen one is missing or
damaged, the menu says so and doesn't start with somebody else.

**Settings**, Scorpion in Temple, puts anybody else in the place of the opponent whom the
player meets there, with the game's own way to fight ([how](soul-instances.md)).

The image is read once. Its 28 fighters become 28 folders in a few seconds, and
later launches need only those. Only "Toasty!" and the voices of Temple's opening still
read the image itself.

### Update, import again and delete

An import writes `imported.json` into each package. It says which donor the package came from and
holds a digest of all its files, so the application can tell three cases apart, also for packages of
SOUL I and II, which had no such file:

| The package | An import or an update |
|---|---|
| Is as an import left it, but older | Writes the new one in its place |
| Is as an import left it, and up to date | Leaves it |
| Was changed, or somebody else made it | Leaves it, and says so |

**Import again**, for one character, also works on a changed one. It asks first. What you changed isn't
lost: the old package moves to `characters-kept/`, beside `characters/`. **Delete** does the same with a
changed or self-made package and removes an untouched one, which the image can bring back. If a story or a run
plays that character, the question says so, and it goes on with Sub-Zero. Saves stay as they are.

Packages made from an image contain pictures and sounds of that game. They are for
your own use. Don't pass them on.

## Make a character

1. Add the example in the menu, or write it from the command line:

   ```sh
   soul new characters/shade shade "Shade"
   ```

2. Change something: a number in `moves/spark.json`, a color in `palettes.json`,
   a picture in `sprites/`.
3. Check it. This reads the package as the game does and names the first mistake:

   ```sh
   soul check characters/shade
   ```

4. Choose the character under **Play**, in **Story** or **Randomizer**, and start. A change
   takes effect the next time a stage opens.
5. To give a character of your own to somebody, pack him:

   ```sh
   soul pack characters/shade shade.soul
   ```

`soul` is built beside the application (`cmake --build ... --target soul`). It isn't
part of the packages. The menu covers steps 1, 3 and 4 without it.

Start from the example rather than from nothing: it has every pose that the game
asks for, and one simple move of each main sort, a projectile and a rush.

## The package

A package is a folder, or the same folder as a ZIP file with the ending `.soul`.
If both exist for one character, the folder counts.

| File | Content |
|---|---|
| `soul.json` | Who he is, and the format's version |
| `character.json` | Moves, powers, voices, combos, outfits |
| `animations.json` | What the player's states show |
| `moves/NAME.json` | A move: its command, cost and program |
| `poses.json` | Optional: which [poses to make](soul-poses.md) out of his others |
| `imported.json` | Written by an import. Not needed, and best left alone |
| `projectiles.json`, `reactions.json` | What moves throw, and what happens to whom they hit |
| `art.json`, `effects.json` | How the pictures of moves are put together |
| `palettes.json` | The colors: `body`, and one list for each palette of a move |
| `origins.json` | Which dot of a picture lies on the character's place |
| `sprites/NAME.png`, `art/NAME.png`, `icons/NAME.png` | His poses, the pictures of moves, the pictures of powers |
| `sounds.json`, `sounds/NAME.wav` | His sounds |

```json
{"soul": 1, "id": "shade", "name": "Shade", "game": "mkmsz", "revision": 1}
```

`soul` is the version of the format. A program that knows only older versions
refuses the package and says so. `game` names the vocabulary that the definitions
use. `revision` is the author's own count. For the Trilogy's fighters it rises when an import writes something else than before,
which is how an older package is told.

**Names** use `a` to `z`, `0` to `9`, `-` and `_`, up to 39 letters. **Pictures** are
PNG: with a palette (its colors are matched to the package's lists), or with 32 bits
a dot. Transparent dots are color 0. `body` may have 31 colors, and so may an art. **Sounds** are WAV, 16 bits, one channel, 2,000
to 43,000 samples a second, with an optional loop. **JSON** is plain JSON. A key that
isn't known is a mistake, so that a typing error can't pass in silence.

## Definitions

### Measures

| Quantity | Unit |
|---|---|
| Distance | Dots of a picture. Forward and down are positive. |
| Time | Steps of the simulation, 30 in a second. `window`, `held` and `cooldown` count 60 in a second. |
| Speed | Dots in a step; `gravity` adds to the downward speed in every step |
| `rate` of an animation | Steps for each picture |
| `box` | `[far, top, width, height]`: the edge farthest ahead of him and the upper edge, then the size |

The character's place is a point above his feet: so many dots above the ground as `ground` in
`character.json` says, 119 without it. An origin counts from the upper left corner of the picture. Without an entry in
`origins.json` a sprite stands on the ground in the middle, and a picture of a move
lies around its place. The strikes, projectiles and effects of a fighter with another `ground` move with it.

### character.json

| Key | Meaning |
|---|---|
| `moves` | The names of up to 12 files in `moves/` |
| `powers` | For each power of the game: `icon` (a picture of 28 by 28 dots, `"stock"` or `"empty"`) and `help` (parts, each a list of lines of up to 19 capital letters, `"stock"` or `"empty"`) |
| `keeps` | Moves of Sub-Zero that he keeps: `spine-rip`, `polar-blast`, `freeze-on-contact`, `ice-clone`, `ice-blast` |
| `needs` | `{"super-slide": "freeze-on-contact"}`: a power that opens with another one |
| `voices` | `attack` (2), `hit` (4), `launched` (2), `jump`, `swept`, `landing`, `slide`: one sound or a list |
| `throw_sounds` | `reach`, `throw`, `release` |
| `combos` | `high-punch` and `high-kick`: what may follow, as a tree. Without them he has Sub-Zero's. |
| `outfit` | The body colors that an outfit changes, and which of `red`, `green` and `blue` is his own |
| `overdrive` | Colors and time of the pulse for Polar Blast's Cryo Overdrive |
| `puffs` | An effect that he gives off in bursts, like smoke |
| `run_rate` | Steps for each picture while running |
| `ground` | How many dots his place lies above the ground, 60 to 200. Usually 119. Each of the Trilogy's fighters has his own, from 112 to 132 |

A move takes the place of one **power**: `ice-blast`, `directional-ice`,
`air-ice-blast`, `ice-clone`, `ice-shatter`, `super-slide`, `freeze-on-contact` or
`polar-blast`. It opens with the experience or the Randomizer's pickup of that
power, and the menu shows it there. `slide` can't be taken, because the game gives it
to everybody from the start.

### animations.json

Each name has up to eight phases, and each phase is a list. The game asks for the
player's states by name: `stance`, `walk-forward`, `jump`, `high-punch`, `throw` and
so on. A state that is missing falls back to `stance`. `combo-2`, `combo-3` and `combo-4` are
room for more pictures of combos. `impaled` is for Earth's spikes and is the end of `knockdown` without it.

Eight more take their places in scripts that the game keeps for itself, on ropes, ledges and posts
and for calling powers: `rope-climb`, `rope-turn`, `rope-catch`, `rope-hit`, `ledge-grab`, `ledge-hang`, `balance`
and `cast`. Any number of pictures is spread over [the places there](soul-poses.md#where-they-go-in-the-game).

 All other names are for moves. An animation that ends without
a loop stays on its last picture.

| Item | Meaning |
|---|---|
| `"stance-1"` | Shows that sprite |
| `{"show": "stance-1", "down": 4}` | The same, 4 dots lower |
| `{"quick": "stance-1"}` | The same, and on to the next item in the same step |
| `{"loop": 0}` | Back to an item of this phase, counted from 0 |
| `{"go": ["low-punch", 1, 0]}` | To an item of a phase of another animation |
| `{"move": 3}`, `{"rate": 2}`, `{"sound": "step"}`, `{"do": "flip"}` | Moves him forward, changes the pace, plays a sound, turns him |

`"run-start": "run"` gives an animation a second name.

### Art, effects and sounds

```json
{"spark": {"palette": "spark", "flight": [["spark-1", 2], ["spark-2", 2]], "loop": 0}}
```

An art has `flight` (pairs of a picture and its steps, and a third number to lower it),
and may have `loop`, `impact` with `impact_palette`, `held` for a hand, `tension`
for a rope, and `directions`: eight lists for a projectile that turns.

An effect has `frames` and `steps`, and may have `palette`, `drift` (a speed ahead and down), `keep`
(its memory is used again, for effects that come in quick succession) and `reserve` (it
stays away when the game has fewer free objects than this).

A sound is `{"wave": "sounds/a.wav"}` with `level`, `volume`, `length` or `plays`
(pairs of start and length in seconds). `{"layers": [...]}` plays up to four together,
`{"any": ["a", "b"]}` picks one, and `{"game": 137}` is a sound of the game.

## Move programs

```json
{
  "title": "Spark",
  "power": "ice-blast",
  "cost": 32,
  "commands": [{"press": "low-punch", "sequence": ["forward", "forward"], "window": 32}],
  "program": [
    {"do": "begin", "face": false},
    {"do": "animate", "animation": "cast", "rate": 3},
    {"do": "throw", "projectile": "spark"},
    {"do": "wait", "steps": 10},
    {"do": "finish", "rate": 3},
    {"do": "end"}
  ]
}
```

`cost` is ice, of 166. A move may also say `in_air` (there too), `only_in_air`, `enemy_within` (dots),
`cooldown`, `held` (how long high punch was down before its release), `together` (moves with
the same number may each have one projectile out) and `again_ends_it`.

A **command** has `press` (one or two of `high-punch`, `low-punch`, `high-kick`,
`low-kick`, or `run` with `"hold": "block"`), or `"release": "high-punch"`, or only a
`sequence`: up to six of `up`, `down`, `forward`, `back`, the last one last. A move for the
ground and one with `only_in_air` may have the same command. In the air the game takes one button,
not two together.

### Steps

| `do` | What happens |
|---|---|
| `begin`, `end` | Between them he does nothing else. `begin` pays the cost and turns to the enemy unless `"face": false`. |
| `face`, `turn` | Turns to the nearest enemy, or around |
| `animate`, `show`, `next`, `finish` | A whole phase; one picture; the ones after it; the rest. `start` hands an animation to the next leap. |
| `wait` | `steps` |
| `move`, `stop`, `pass`, `hover` | Forward at a speed; no longer; through fighters, or without falling, for one step |
| `leap` | A jump with `y` and `gravity`, and `forward` (where he looks) or `x` (away from the nearest enemy, as the game counts it). Optionally `steer`, a `strike` with `strike_when` (`rising`, `falling` or `always`), `back_x` and `back_y` for the way back after it touched somebody, and another gravity after a block |
| `sink`, `rise`, `behind`, `above` | Into the ground, out of it, to the enemy's other side, and over the enemy at a `height` |
| `steer` | The pad moves him through the air for one step, with `x` and `y` for the speed. `climb` lets him rise, up to the `ceiling`. |
| `shield` | Nothing touches him for so many `steps`. He may `blink`. |
| `strike` | Tests a box for some steps. `every_step`, `hit` and `blocked` are lists of steps. |
| `throw`, `hold` | A projectile; something that is in his hands until then |
| `hurt` | More `damage` for the enemy whom one of his reactions still holds |
| `carry` | Takes along the enemy whom a `carried` reaction holds |
| `effect`, `afterimage`, `quake`, `shake`, `sound` | What the words say |
| `vanish` | Enemies lose him. It costs ice at every interval until it is used up. |
| `repeat` | `count` times the `steps`, one of which has to take time |
| `cooldown` | Starts the move's cooldown now |

Lists of steps may lie inside each other up to four deep. A move with `grab` in place of
`program` is a throw in the air, as in Cyber Smoke's
[air-throw.json](../absolute-zero/soul/fighters/cyber-smoke/moves/air-throw.json).

### Projectiles, strikes and reactions

A projectile has `art`, `speed` (or `speeds`, one for each step, and `quick_speeds`
against an enemy who is still reacting), `at`, `level`, `sound`, a `strike`, and
optionally `checks` (boxes for the first pictures, before it flies), `trail`, `hum`,
`wrap` (it comes back from the other side of the screen), `impact`, `homing` and `rope`.

| Key | A projectile that |
|---|---|
| `from` | starts at `him`, at the `enemy`, or on the `floor` below the enemy |
| `y`, `gravity` | flies up or down, or falls |
| `floor`, `foot`, `bounce` | at the ground stops (`stop`), jumps up again (`bounce`, with so many percent of its speed) or goes off (`burst`). `foot` is how far its lower edge is from its place. |
| `life`, `blast` | ends after so many steps, with a second strike |
| `returns`, `steer` | turns around after so many steps; follows the pad up and down |

`at` is where it starts, seen from his place. A picture that was drawn together with a pose has that in
its origin already and needs `[0, 0]`.

A **strike** is `{"box": [...], "damage": 20, "blocked_damage": 2, "reaction": "pushed"}`,
and `unblockable` for a grab. That is the game's own mark, and its enemies don't look at it:
one who guards takes the `blocked_damage`. The reaction is one of the game's (`hit`, `pushed`,
`stumble`, `sweep`, `knockdown`, `launch`, `uppercut`, `freeze`) or one from `reactions.json`:

| `do` | The enemy |
|---|---|
| `knockback` | flies with `x`, `y` and `gravity` |
| `stagger` | slides back with `push`, and may `blink` |
| `stand` | stands still for `steps` |
| `carried` | hangs on the attacker |
| `shocked` | is held in front of him, swaying |
| `reeled` | is pulled in, then dazed |
| `lifted` | goes up to a `height` with the speed `rise`, may hang there for `steps` with some `sway`, and falls with `x`, `y` and `gravity` |
| `dazed` | stands helpless for `steps`. May `sway`, or turn around every `spin` steps. |

## Limits

* One character plays. A second one can stand in for Temple's Scorpion, as a body without moves of his own: [several fighters](soul-instances.md). All other enemies are the game's.
* 12 moves, 16 commands, 8 projectiles, 6 reactions, 28 sounds of his own (waves) and 48
  names for sounds, 512 poses, 128 pictures of moves and 24 palettes. Everything together has 704 KiB of the game's memory. A stage doesn't
  open with a character who needs more, and says so.
* A picture has up to 31 colors and up to 256 dots on a side. A pose is best kept
  below 128 by 128.
* The steps above are what a move can do. A new kind of step is C code in
  [act.c](../absolute-zero/soul/act.c). There is no scripting language: nothing in
  the Trilogy's 28 fighters needed one, and a program made of steps can be checked in full
  before it runs.
* A package can't change the game's rules, stages or enemies.

## In the code

| Part | Where |
|---|---|
| JSON, ZIP, PNG and WAV readers, package checks, binding of definitions | [byward/soul/](../byward/soul/), [soul.h](../byward/include/byward/soul.h) |
| The vocabulary of this document as tables | [forms.c](../absolute-zero/soul/forms.c) |
| Reading a character and checking what he refers to | [character.c](../absolute-zero/soul/character.c) |
| Turning him into the game's tables, pictures and sounds | [build.c](../absolute-zero/soul/build.c), [body.c](../absolute-zero/soul/body.c), [sounds.c](../absolute-zero/soul/sounds.c), [icons.c](../absolute-zero/soul/icons.c) |
| Running moves, projectiles and reactions | [act.c](../absolute-zero/soul/act.c) |
| Taking the Trilogy's fighters out of the owner's image | [extract.c](../absolute-zero/soul/extract.c), [fighters/](../absolute-zero/soul/fighters/) |
| The example | [starter.c](../absolute-zero/soul/starter.c), [starter/](../absolute-zero/soul/starter/) |
| Poses made out of others | [poses.c](../absolute-zero/soul/poses.c), [cutout.c](../byward/soul/cutout.c) |
| Installed packages | [roster.c](../absolute-zero/soul/roster.c) |

**The Trilogy's fighters.** A folder under `fighters/` holds the definitions of one and
`import.json`, which says where in the image each picture, color and
sound lies. The poses, combos, voices, colors and icons of 24 of them are written by
[roster.py](../absolute-zero/soul/fighters/roster.py) from a *plan* of some lines in
[plans/](../absolute-zero/soul/fighters/plans/): the fighter's number, which of his scripts belong to
which move, and what his sounds are. Moves, projectiles and reactions are written by hand.
Sektor, Reptile, Rayden and Cyber Smoke go through
[recipe.py](../absolute-zero/soul/fighters/recipe.py) with a description of the MKMSZ-Randomizer.
[matrix.py](../absolute-zero/soul/fighters/matrix.py) writes the [table](soul-characters.md) of everybody.

**Another donor game** needs an extractor that writes the same package. Nothing after
that point knows where a package came from.

**Another game on Byward** brings its own forms and its own runtime. `byward/soul`
stays as it is, and `game` in the manifest keeps the packages apart.
