# SOUL: characters as data

SOUL, the Scriptable Object & Unit Loader, loads fighters from packages on disk.
A package holds a character's definitions, pictures, colors, sounds, commands and
moves in open formats. Adding or changing one needs a text editor and a paint
program, not a compiler. [SOUL I](campaigns/soul/soul1.md) reports how it was made
and checked, [SOUL II](campaigns/soul/soul2.md) how it learned the rest of the
Trilogy's fighters, [SOUL III](campaigns/soul/soul3.md) how they stand, climb and
are kept up to date, [SOUL IV](campaigns/soul/soul4.md) how their moves are compared with the original, and [SOUL V](campaigns/soul/soul5.md) how close they and everything else are now. [All of them with their moves](soul-characters.md).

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
| Import character, From installed Trilogy | Imports from the private bank prepared by **Options → Install Trilogy**. |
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

A first direct ROM import also prepares the private Trilogy bank in a writable
profile. Use **From ROM** again whenever desired, even with the bank installed.
Older profiles migrate from the remembered path when it is still readable.
The 28 fighters have their own folders. The bank supplies "Toasty!" and
Temple voices and allows later imports after the source moves. Use **Options**
to rebuild it from your own image. Keep both the bank and fighter files private.

Walking and running effects are intentionally quiet. Animation timing, random
choices, attacks and landing sounds stay active. The runtime applies this
policy to existing packages without rewriting character files.

### Update, import again and delete

An import writes `imported.json` into each package. It says which donor the package came from and
holds a digest of all its files together and a number for each one, so the application can tell these cases apart, also for packages of
SOUL I and II, which had no such file:

| The package | An import or an update |
|---|---|
| Is as an import left it, but older | Writes the new one in its place |
| Is as an import left it, and up to date | Leaves it |
| Is from SOUL III or later, older than this version, and you changed it | Brings the new files and keeps yours, see below |
| Was changed in another case, or somebody else made it | Leaves it, and says so |

**A changed character is updated file by file.** Every file that you didn't touch is replaced by the new one. A file that you changed or added stays as you left it.
In a file with many entries, such as `projectiles.json`, your version stays and gets the entries that are new. Entries, pictures and sounds of the old version that your
files still name stay too. So your own move goes on as you wrote it, and the other moves get the corrections. The old package moves to `characters-kept/` as it was. If the result
can't be loaded, for instance because an edited file was broken before, nothing is changed and the character stays old.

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
| `voices` | Any of `attack` (2), `hit` (4), `launched` (2), `jump`, `swept`, `landing`, `slide`: one sound or a list |
| `throw_sounds` | `reach`, `throw`, `release` |
| `combos` | `high-punch` and `high-kick`: what may follow, as a tree. Without them he has Sub-Zero's. |
| `outfit` | The body colors that an outfit changes, and which of `red`, `green` and `blue` is his own |
| `overdrive` | Colors and time of the pulse for Polar Blast's Cryo Overdrive |
| `puffs` | An effect that he gives off in bursts, like smoke |
| `run_rate` | Steps for each picture while he runs |
| `walk` | How he walks: `forward` and `back` in dots for each step, 1 to 10, and `forward_rate` and `back_rate`, the steps for each picture, 1 to 20. What is missing is Sub-Zero's: 4.4 dots forward and 3 back |
| `stance_rate` | Steps for each picture of the stance, 1 to 20. Without it 3 |
| `strikes` | How far his ordinary blows reach, as a `box` for each of `high-punch`, `low-punch`, `high-kick`, `low-kick`, `roundhouse`, `sweep-kick`, `uppercut`, `duck-punch`, `duck-low-kick`, `duck-high-kick`, `jump-kick`, `jump-punch`, `flip-punch` and `flip-kick`. What is missing is Sub-Zero's. Damage and reaction stay the game's. The game looks at nine points of a box, so one wider than 60 dots has gaps between them. The edge farthest ahead may lie up to 48 dots beyond the width |
| `ground` | How many dots his place lies above the ground, 60 to 200. Usually 119. Each of the Trilogy's fighters has his own, from 112 to 132 |

A move takes the place of one **power**: `ice-blast`, `directional-ice`,
`air-ice-blast`, `ice-clone`, `ice-shatter`, `super-slide`, `freeze-on-contact` or
`polar-blast`. It opens with the experience or the Randomizer's pickup of that
power, and the menu shows it there. `slide` can't be taken, because the game gives it
to everybody from the start.

### animations.json

Each name has up to 32 phases, and each phase is a list. The game asks for the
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
| `{"move": 3}`, `{"rate": 2}`, `{"sound": "step"}`, `{"do": "flip"}` | Moves him forward, changes the pace, plays a sound of his (any number of them, also one with `any`), turns him |

`"run-start": "run"` gives an animation a second name.

### Art, effects and sounds

```json
{"spark": {"palette": "spark", "flight": [["spark-1", 2], ["spark-2", 2]], "loop": 0}}
```

An art has `flight` (pairs of a picture and its steps, and a third number to lower it),
and may have `loop`, `impact` with `impact_palette`, `away` for what flies off after an impact, `held` for a hand, `tension`
for a rope, and `directions`: eight lists for a projectile that turns.

An effect has `frames` and `steps`, and may have `palette`, `drift` (a speed ahead and down), `keep`
(its memory is used again, for effects that come in quick succession) and `reserve` (it
stays away when the game has fewer free objects than this).

A sound is `{"wave": "sounds/a.wav"}` with `level`, `volume`, `length` or `plays`
(pairs of start and length in seconds) and `pitch` (−24 to 24 half tones, which also makes it shorter or longer). `{"layers": [...]}` plays up to four together,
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
| `motion` | A whole piece of a move, tick by tick: [see below](#motion) |
| `move`, `stop`, `pass`, `hover` | Forward at a speed; no longer; through fighters, or without falling, for one step |
| `leap` | A jump with `y` and `gravity`, and `forward` (where he looks) or `x` (away from the nearest enemy, as the game counts it). Optionally `steer`, a `strike` with `strike_when` (`rising`, `falling` or `always`), `back_x` and `back_y` for the way back after it touched somebody, and another gravity after a block |
| `sink`, `rise`, `behind`, `above` | Into the ground, out of it, to the enemy's other side (`distance`, below 0 for this side, `height`, and `"turns": false` to look on), and over the enemy at a `height` |
| `steer` | The pad moves him through the air for one step, with `x` and `y` for the speed. `climb` lets him rise, up to the `ceiling`. With `about`, a height above the floor, he sways when nobody steers: `lift` draws him up while he is below it, `sink` down while he is above. |
| `shield` | Nothing touches him for so many `steps`. He may `blink`. `sound` is heard after `sound_after` steps and then every `sound_every`. |
| `strike` | Tests a box for some steps. `every_step`, `hit` and `blocked` are lists of steps. |
| `throw`, `hold` | A projectile; something that is in his hands until then |
| `hurt` | More `damage` for the enemy whom one of his reactions still holds |
| `carry` | Takes along the enemy whom a `carried` reaction holds |
| `effect`, `afterimage`, `quake`, `shake`, `sound` | What the words say. An effect may be `x` and `y` away from him. An afterimage comes back `every` so many steps, and `follows` him for the first ones. |
| `vanish` | Enemies lose him. It costs ice at every interval until it is used up. |
| `repeat` | `count` times the `steps`, one of which has to take time |
| `cooldown` | Starts the move's cooldown now |

Lists of steps may lie inside each other up to four deep. A move with `grab` is a throw in the air. With a `program` beside it, the grab only says who can be reached, and the program says what happens. Without one it is the game's own, as in Cyber Smoke's
[air-throw.json](../absolute-zero/soul/fighters/cyber-smoke/moves/air-throw.json).

### Motion

`motion` holds a list of `poses`, each for some **ticks**, of which a step has two. It is what [drafter.py](../tools/trilogy/drafter.py) writes from
a recording of the original, and the way to say exactly what happens when.

```json
{"do": "motion", "poses": [
  {"picture": "kick-1", "ticks": 4, "sound": "shout"},
  {"picture": "kick-2", "ticks": 8, "x": 12, "y": -6, "gravity": 0.5},
  {"ticks": 6, "x": 4}],
 "strike": {"box": [70, 0, 50, 40], "damage": 20, "reaction": "pushed"}, "strike_from": 4, "strike_ticks": 8, "lands": true}
```

| A pose may have | Meaning |
|---|---|
| `picture`, `hidden` | What is shown. Without either the last picture stays |
| `x`, `y`, `gravity` | Speeds in a step, as everywhere. What isn't said goes on as before |
| `shift_x`, `shift_y` | He is moved so far at once |
| `turn`, `sound`, `down` | Turns him round, is heard, and draws the picture lower |

| The motion may have | Meaning |
|---|---|
| `strike`, `strike_from`, `strike_ticks` | What it hits with, from which tick, and for how many |
| `hit`, `blocked` | Steps in place of the rest once it has hit, or met a guard |
| `lands` | It ends when he reaches the ground |
| `passes` | He goes through others |
| `aim` | He travels so far that he ends at this distance from the enemy, up to 100 dots farther or less far than his speeds say |
| `aim_ticks` | He is there after so many ticks and goes on as fast, for a motion with `lands` that has ticks to spare |
| `keeps` | The nearest that he comes to the enemy, as if the bodies pushed each other |
| `climbs` | How strongly he flies up or down toward the enemy's height |
| `meets` | `hit` begins at this distance from the enemy, without a strike |
| `strikes_behind` | The strike lies behind him |
| `until` | How it ends: `end`, or when his `projectile` or `rope` is gone |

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

| `through`, `blocked_x`, `blocked_y` | flies on after a hit; bounces off a guard with these speeds |
| `turned` | shows its picture, and strikes, the other way round |
| `strike_from`, `strike_until`, `delay` | can hit only from this step on, and until this one; appears so many steps later |
| `speed_for` | is thrown slower at an enemy who is nearer than so many dots |
| `rolls`, `floor_sound`, `floor_sound_2` | keeps so many percent of its speed at each touch of the ground, and what is heard at the first and the later ones |
| `hum`, `hum_every`, `hum_at` | is heard again after so many steps, halves included, or once in this step |
| `wrap_at` | with `wrap`, leaves the screen so many dots from its middle and comes in at the other edge |
| `y_speeds` | goes up or down with a speed for each step, like `speeds` |
| `blocked_at` | bounces off a guard from here, `[x, y]` beside its place |

`checks` may say at which `step` each box counts. `rope` may have `"waits": false`, so that he goes on before it is back.
`homing` may have `hits_on_arrival`.

`impact` is what is left at a hit. It lies where the projectile or the `enemy` was (`at`), `x` and `y` beside it, and may `follow` the enemy, be `turned`, or
go on with a `speed` for `speed_steps`. `sound` is heard at a hit and `blocked_sound` at a guard; `only_hits` shows nothing at a guard, `blocked_x` puts it elsewhere there, and
`blocked_from` leaves out so many of its steps. `away_x`, `away_y`, `away_at`,
`away_turned` and `away_sound` send the art's `away` pictures off from there.

`at` is where it starts, seen from his place. A picture that was drawn together with a pose has that in
its origin already and needs `[0, 0]`.

A **strike** is `{"box": [...], "damage": 20, "blocked_damage": 2, "reaction": "pushed"}`,
and `unblockable` for a grab. That is the game's own mark, and its enemies don't look at it:
one who guards takes the `blocked_damage`. The reaction is one of the game's (`hit`, `pushed`,
`stumble`, `sweep`, `knockdown`, `launch`, `uppercut`, `freeze`) or one from `reactions.json`:

| `do` | The enemy |
|---|---|
| `knockback` | flies with `x`, `y` and `gravity` |
| `stagger` | slides back with `push` for `steps`, and may `blink`. `at` brings him to this distance first. With `gravity`, somebody who is hit in the air slides on his level and falls then |
| `stand` | stands still for `steps` |
| `carried` | hangs on the attacker |
| `shocked` | is held in front of him, swaying |
| `reeled` | is pulled in, then dazed |
| `led` | is put at each of the `places` in turn, for `ticks`, seen from him who holds him: `x`, `y`, a `pose` (`same`, `hit`, `fall`, or the `next` one of a fall), and `damage` and `sound` there. Then falls with `x`, `y` and `gravity`. `alone` counts the places from where the enemy was. `faces_him` turns the enemy |
| `lifted` | goes up to a `height` with the speed `rise`, may hang there for `steps` with some `sway`, and falls with `x`, `y` and `gravity`. `drift` moves the enemy sideways from step `drift_from` on |
| `dazed` | stands helpless for `steps`. May `sway`, or turn around every `spin` steps. With `push` he is thrown back first, and `pull` draws him near again, faster in every step, up to the distance `stop` |

`stagger` and `dazed` may have a `sound`, first after `sound_after` steps and then every `sound_every`.
A projectile and a strike may say `"blocked_damage": 0`.

## Limits

* One character plays. A second one can stand in for Temple's Scorpion, as a body without moves of his own: [several fighters](soul-instances.md). All other enemies are the game's.
* 12 moves, 16 commands, 12 projectiles, 6 reactions, 28 sounds of his own (waves) and 48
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
| Installed packages, and updating changed ones | [roster.c](../absolute-zero/soul/roster.c), [merge.c](../absolute-zero/soul/merge.c) |

**The Trilogy's fighters.** A folder under `fighters/` holds the definitions of one and
`import.json`, which says where in the image each picture, color and
sound lies. The poses, combos, voices, colors and icons of 24 of them are written by
[roster.py](../absolute-zero/soul/fighters/roster.py) from a *plan* of some lines in
[plans/](../absolute-zero/soul/fighters/plans/): the fighter's number, which of his scripts belong to
which move, and what his sounds are. Sektor, Reptile, Rayden and Cyber Smoke go through
[recipe.py](../absolute-zero/soul/fighters/recipe.py) with a description of the MKMSZ-Randomizer.
Special moves, projectiles, reactions and the reach of ordinary blows are measured in the running original and written by
[drafter.py](../tools/trilogy/drafter.py) and [normals.py](../tools/trilogy/normals.py), after `roster.py` and `poses.py`. [compare.py](../tools/trilogy/compare.py) lays
the result beside the original ([how](campaigns/soul/soul4.md#how-a-move-is-compared), [blows and combos](campaigns/soul/soul5.md#blows-movement-and-combos)).
[matrix.py](../absolute-zero/soul/fighters/matrix.py) writes the [table](soul-characters.md) of everybody.

**Another donor game** needs an extractor that writes the same package. Nothing after
that point knows where a package came from.

**Another game on Byward** brings its own forms and its own runtime. `byward/soul`
stays as it is, and `game` in the manifest keeps the packages apart.
