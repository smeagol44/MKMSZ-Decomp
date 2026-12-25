# SOUL I: characters as data

SOUL, the Scriptable Object & Unit Loader, replaces the fighter importer of
[Entropy I](../entropy/entropy1.md). Sektor, Reptile, Rayden and Cyber Smoke are
packages on disk now: JSON definitions, PNG pictures and WAV sounds that the
application takes out of the owner's Mortal Kombat Trilogy image once. No compiled
MIPS move is left in the repository or in the program. A new character needs no build.

[The format, and making a character](../../soul.md) ·
[working notes](soul1-continuation.md) ·
[playing](../../../absolute-zero/RUN.md#other-fighters)

## How it works

**Three owners.** [byward/soul](../../../byward/soul/) opens packages, checks them, reads
JSON, PNG, WAV and ZIP without a new dependency, and binds definitions to a
vocabulary that the game hands in. [absolute-zero/soul](../../../absolute-zero/soul/)
has that vocabulary, builds the game's own tables from a package and runs the moves. The
[Randomizer](../../../absolute-zero/randomizer/) only chooses who plays.

**Extraction.** A template for each fighter is in the program: his definitions, and
`import.json` with the places of his pictures, colors and sounds in the Trilogy image.
Extracting all four takes under a second. After that the loader sees no difference
between them and a character that somebody drew.

**Building.** When a stage opens, a package becomes what the game expects:
animations and packed poses in the file format of its own fighters, pictures of moves, sounds in
unused chains of its sound bank, icons, help texts, commands and combos. This
happens in the private copy of the image in memory, in about a tenth of a second.

**Moves are data.** A move's JSON compiles into a list of steps when the package
loads. One resumable function per kind of process in
[act.c](../../../absolute-zero/soul/act.c) runs them all. When a step has to wait, or calls one
of the game's functions, it gives control back to the machine and is called again
later. Its whole state is a few words in the guest's stack frame. So a move ends
when the game ends its process, works the same with the interpreter alone and
with recovered C, and nothing about it lives outside the machine's memory.

**Cryo Overdrive** was a proof in the reference and open in Entropy I. It is part of the
runtime now: a character with `overdrive` in his definitions gets it with Polar Blast.

**No scripting language.** The four fighters' 18 moves need 30 kinds of steps, a few
reactions and parts such as homing or a rope. A program made of them can be checked
before it runs: the types, the names, that a loop takes time, how deep lists go.
A script could do more only by being able to do anything.

**Where a fighter's facts come from.** The definitions were written against the
[MKMSZ-Randomizer](https://github.com/smeagol44/MKMSZ-Randomizer) at `6c86468`. Its
descriptions, its translation from 60 to 30 steps a second and its places in the
donor were reused. Its MIPS compiler was read as the specification of each move.

## Against the compiled fighters

Both versions played the same input tapes on the same seeds. After steps on each
tape the state line and 30 objects of the game's pool were compared. This ran on a private build of the commit before the change.

| Check | Result |
|---|---|
| Each of the 18 special moves, with an enemy who is hit, guards or is missed where the move touches one: 46 inputs, every step | equal ([moves.tsv](soul1/moves.tsv)) |
| Random play, all four, six stages, 192 runs of 2,000 steps, every fifth step | 172 equal, 19 with the two differences below, one that only the new version finishes ([random.tsv](soul1/random.tsv)) |
| All sounds of each fighter, rendered from both banks | identical samples. The first comparison showed three of Reptile's a hundredth of a semitone too high, which is fixed |

The random runs found mistakes of the new version that single moves had not shown, and
they are fixed: a teleport in the air used the wrong ground and could stop the game, the
fall after the air throw began too slowly, and one of the reactions took a place that
two enemies use to hold the player.

**What differs, and is intended:**

* *Cyber Smoke's pictures have their own size.* The old recipe put up to three blank columns
  and rows before 129 of them, because the file then packs better. The game measures a fighter
  by his picture, so a contact, a landing or the spread of the pieces when he is crushed
  could be some units off. An earlier version of this report blamed merged poses; that was wrong.
  Control: with the same blank columns and rows added to the package (`--padded`), all 9 of
  his runs that differed are equal.
* *Reptile's forceball or acid that hits in its very first step does so.* The old code left the
  projectile's previous position unset, and the game sometimes found a wall between that
  and the enemy. Control: without the line in `act.c` that sets it (`drawn_here` after
  `F_OFFSET`), all 10 of his runs are equal.

The run without an end is Rayden, seed 4, stage 5: the [freeze](#the-original-game) that was on main. The old
version with only that fix plays it equally. No difference is left without a cause that such a
control confirms.

**Replay it.** [parity.py](../../../absolute-zero/tests/parity.py) plays the recorded
inputs in both versions, and compares the state line and 30 places of the actor pool. It
needs both images and stays private; the files here hold only inputs and digests.

```sh
git worktree add ../before 156ea5e      # build its `probe` like this version's
soul extract MKT.z64 FOLDER
parity.py OLD/probe NEW/probe MKMSZ.z64 MKT.z64 FOLDER docs/campaigns/soul/soul1/moves.tsv
parity.py OLD/probe NEW/probe MKMSZ.z64 MKT.z64 FOLDER --random 1 9 2 --steps 2000   # seeds 1 to 8, stage 2
```

* Each run opens stage 0 with the seed `abc` and the option `powers`, waits 200 steps, walks
  up to the first enemy and enters the move. It counts only if the move really started.
* No enemy guarded against a move by himself in the inputs that were tried, so the guard is staged:
  until the contact the enemy's action is held at the game's own guard, `0x700`, in both
  versions. The column `guard` has the steps. What follows the contact is the game's.
* The air throw has only a hit, since it does nothing without an enemy in reach. Invisibility
  and teleport touch nobody. The shocker can be guarded: the enemies of the game don't look at
  the mark for a grab that it carries, before as now.
* An edit shows: with 31 instead of 32 as the shocker's `damage`, its hit differs from step
  598 on and the other 12 inputs of Rayden don't. With the 32 back, all are equal.

## The original game

SOUL adds nothing to a game without a character. The checks of the earlier campaigns:

| Check | Result |
|---|---|
| Campaign replay, 37,376 steps | digest `7dc16d36`, as before |
| Temple, encounter and duel replays, the live Temple | `b1087c80`, `f33831c0`, `6d82f43a`, `2c02fb00`, as before |
| Recovered C against the interpreter, whole campaign | 5,576,706 calls compared, 0 differences |
| The same on Temple, every call | 261,259 compared, 0 differences |
| Both ways in step, campaign and Earth | 41,376 steps, 0 different |
| Stage paths and campaign paths | 16 and 70, 0 failures |
| Randomizer: every placement of the known seeds | 0 failures |
| "Toasty!" and the announcer's voices against the reference | 0 bytes different |
| Sounds of live play | 70 placements, 0 failures |
| CTest | 29 tests, none needs a game |

After that, the four fighters and the example played 600 random runs of 2,500 steps on all eight
stages without an error, and lost all their lives in the story three times each: they
came back at the checkpoint every time and the title followed.

**A freeze that was on main.** One of these runs never ended, in the old version either. The
drawing of Aurora VI ([queue.c](../../../absolute-zero/game/queue.c)) entered a face in its table
for finding faces again and then dropped it if it reached beyond four screens, as the
console does. The next face took the same place, and two with the same texture made a
chain without an end. The whole application would have stopped. It needs no
character or Randomizer. Faces are entered after that decision now, and the test
[queue](../../../absolute-zero/tests/queue.c) hangs without the change.

## In the application

**Extras → S.O.U.L.** in the main menu imports the Trilogy image or a `.soul` file, also by
drag and drop. Its list shows who is installed, with a portrait and his moves and
commands, adds an example character, and opens the folder. **Character**, under Play in
Story and in Randomizer, only chooses who plays. A damaged package stays in the list
with its first mistake, by file and line, and can't be chosen. If a chosen character
is gone or damaged, the choice stays, the menu says what helps, and nothing starts with
somebody else in his place. Runs, extras and the old choice of a fighter from Entropy I are
kept: if that fighter isn't installed, an old Trilogy path is imported by itself, also next to
other characters.

The example, *Ember*, is drawn by the program. It is a whole character without
anything from either game, so CI can load, check, pack and damage it in tests.

## Validation of packages

A package is somebody else's file. Names can't leave the folder, sizes and counts are
limited before memory is taken, archives are checked for lengths and checksums, and
an unknown key is an error. Every index into a table is found by name and bounded.
A program can't loop without taking time. The tests feed truncated, oversized and wrong
files to each reader. Privately, 1,600 randomly damaged files of the example ran through
loading and building with the address and undefined behavior sanitizers without a finding. No memory of the host can be named from a definition.

A package can still be unfair, ugly or loud.

## What is in the repository

Definitions, places and numbers, all written or generated for this project. The
extractor's templates contain no picture, sound or code of either game. Each
fighter's body palette has 15 colors that the Randomizer had already reduced from the
donor's, as in Entropy I. Packages are written to the player's own folder and are not part of
any download.

## Limits

* Not played on a Steam Deck, with a gamepad or with a sound device by the campaign.
* A character is the player. Two at once, or one as an enemy, isn't possible yet: moves,
  projectiles and notes in [act.h](../../../absolute-zero/soul/act.h) belong to one `Cast`.
* The game has six free places for reactions and sixteen for sounds.
* Changing a package takes effect when a stage opens, not while it runs.

## Recommendations

1. **An editor.** Reading is done by one checked function with exact messages, and packages are
   plain files. A preview of animations and boxes is what is missing most.
2. **More fighters from the Trilogy.** [recipe.py](../../../absolute-zero/soul/fighters/recipe.py)
   writes the mechanical part of a template. Moves are then written from the steps above.
   Scorpion and Noob Saibot share the most with what exists.
3. **Two players.** Make `Cast` a value for each actor, and give its notes and its region of
   memory an index. The move runtime itself keeps nothing between steps.
4. **Loading changes while playing** would make drawing and tuning much faster.
