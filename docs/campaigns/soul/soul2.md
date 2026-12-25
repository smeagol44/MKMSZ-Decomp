# SOUL II: the Trilogy's roster

One import of the owner's Mortal Kombat Trilogy image (N64, USA, Rev. 2) installs 28
playable characters. [SOUL I](soul1.md) had four. The 24 new ones have their own
bodies, normal attacks, combos, throws, voices, special moves, icons and help, and
play in the story and in the Randomizer. All of that is data: no fighter has a line of C.

[Who can do what](../../soul-characters.md) ·
[the format](../../soul.md) ·
[working notes](soul2-continuation.md) ·
[playing](../../../absolute-zero/RUN.md#other-fighters)

## Coverage

| | |
|---|---|
| Characters | 28: everybody that a player can choose, with Khameleon, Human Smoke, Noob Saibot, Ermac and Classic Sub-Zero |
| All special moves | 27 |
| Partial | Shang Tsung, whose morphs are missing |
| Special moves | 117 |
| Combo strings of their own | 105 |
| Left out | Motaro and Shao Kahn, see [Limits](#limits) |

*Full* means that every special move of the Trilogy's list is there and works against this
game's enemies. It doesn't mean that a move is equal to the donor's in every number, or that
somebody has finished the story with the fighter. The [table](../../soul-characters.md) names each
deviation, for example a command in place of a held button.

## How it works

**A plan in place of a recipe.** The Trilogy keeps each fighter in the same form: a table of
75 states that all have, a second table for what only one does, pictures, colors,
combos and sounds. [roster.py](../../../absolute-zero/soul/fighters/roster.py) reads that form. A
[plan](../../../absolute-zero/soul/fighters/plans/) of 10 to 20 lines says what a tool can't
know: which scripts belong to which move, and what the numbers of the sounds mean. From
it come animations, pictures, effects, sounds, combos, icons, outfit and help texts. Moves,
projectiles and reactions are written by hand, as JSON.

**The program itself takes a fighter out of the image.** The generated templates are places
and names only. Python is for a developer who adds a fighter, never for a player. All 28
take 1.2 seconds and 28 MB.

**A longer vocabulary.** Everything new is a general step or key that any package can use:

| New | First needed for |
|---|---|
| `leap` with `strike_when`, `back_x`, `back_y`, `forward` | dives, stomps, square punch, cannonballs, leg grabs |
| `above`: put him over the enemy | Sheeva's stomp, Noob Saibot's teleport slam |
| `steer`: the pad moves him through the air | Sindel's flight |
| `shield`: nothing touches him | Jade's glow, Nightwolf's shield |
| `hurt`: more damage while a reaction holds | bicycle kick, blade fury |
| Projectiles that start at the enemy or on the floor, fall, bounce, stop, wait, blast, return, or follow the pad | bombs, grenades, orbs, ground ice, razor-rangs, hat |
| Reactions `lifted` and `dazed` | fan lift, spinning after the dash, clouds |
| `only_in_air` for moves | air fireballs, dive kicks |

**Limits of the first four that are gone.** Bodies have up to 31 colors where there were 15,
so palettes arrive whole. A character may bring 28 recordings instead of 16: whoever has
his own voice may use the places of Sub-Zero's. Combos are longer, and share one table of up to 40 options.

**A trap in the game's combos.** Combos open only if an enemy stands within
80 units, and the game takes the first option that fits. Three endings could
never be reached until options with a direction were put before those without. The tool does that now, and the
[format](../../soul.md) says it for authors.

## Checks

The images are private, so the runs with a game are repeated locally.
[roster_play.py](../../../absolute-zero/tests/roster_play.py) does the first three rows:

```sh
soul extract MKT.z64 FOLDER
roster_play.py build/absolute-zero/linux-gcc/probe MKMSZ.z64 FOLDER moves      # or: combos, random
```

| Check | Result |
|---|---|
| Every special move, next to an enemy | all 117 start, 104 do damage, 13 have none by design ([moves.tsv](soul2/moves.tsv)) |
| Every string of every combo | all 105 land with every press ([combos.tsv](soul2/combos.tsv)) |
| Random input on all eight stages, mostly 1,200 to 1,500 steps | 532 runs, none stopped with an error |
| Normal attacks, throws, hits, falls, deaths, air throws | looked at as contact sheets, all 28 |
| Address and undefined behavior sanitizers | 28 fighters with random input, and 320 packages damaged on purpose, 51 of which could still be played: no finding |
| One import in the application, in a window | "28 new characters are ready", list, portraits, commands, and the story starts with Sheeva |

**Coming from SOUL I.** An import never touches what is there. [upgrade.py](../../../absolute-zero/tests/upgrade.py)
builds a player's folder with main's own tool (the four fighters, Rayden with an edited move, a character of
the player's own, and another own one in a `.soul` file with the id `scorpion`), then imports twice with this version:

| Check | Result |
|---|---|
| Files that were there | all 970 have the same SHA-256 |
| First import | 23 new, 29 in all, nobody twice. The own `scorpion` stays, so the Trilogy's doesn't come |
| Second import | 0 new, nothing changes |
| Kabal, the edited Rayden and both own characters | play, with the Trilogy image out of reach |

The same in the application's window, with the menus of [PR 203](https://github.com/smeagol44/MKMSZ-Decomp/pull/203)
and a folder from before them: a story save, a second one from the Randomizer's old story, and Reptile chosen there.
Both saves were records made for this test, as in the test `shell`, not from play.

* Slot 1 goes on in Wind with Sub-Zero and slot 2 in Fire with Reptile, before the import and after it. Both saves keep every byte.
* The import says "24 new characters are ready", a second one that all are installed. The Randomizer still has
  Reptile, though the list around him has grown, and a run in progress stays.
* With the Trilogy image moved away, a new story starts with Sonya and a run goes on with Human Smoke. The
  double at the start of the story has the 31 colors of the body.

**The four older fighters** have the same definitions as before. The 46 inputs of
[SOUL I](soul1/moves.tsv) end in equal states at every step in main's build and in this one,
and so do 204 random runs. After the merge of PR 203 the inputs and 48 new random runs were repeated against the new main. Their old packages load unchanged.

**The game without characters** is untouched: outside of `soul/`, the list of templates and
a test, no code of the application or of Byward changed.

| Check | Result |
|---|---|
| Campaign, 37,376 steps | digest `7dc16d36`, 0 mismatches, 0 unproven |
| Temple, encounter, duel, live Temple | `b1087c80`, `f33831c0`, `6d82f43a`, `2c02fb00`, as before |
| Campaign paths and stage paths | 70 cases and all stages, 0 failures |
| Randomizer sweep | 0 failures |
| CTest, whole application | 29 of 29. None needs a game |
| `tools/boundaries.py` | holds: Byward knows no game |

## Limits

* **Not played by people yet.** Damage, cost and cooldown follow the four older fighters. Balance is a
  first guess, and nobody has finished the campaign with a new fighter. No sound
  device, gamepad or Steam Deck was used here.
* **Shang Tsung can't morph.** One character is loaded at a time, with 704 KiB. A morph needs a
  second one in memory, or a switch while playing.
* **Motaro and Shao Kahn are missing.** Their pictures are packed in a way that this
  campaign hasn't decoded, and neither has poses for ducking, climbing or being thrown. They would need drawings
  that the Trilogy doesn't hold.
* **Moves against this game's enemies.** Noob Saibot's cloud holds an enemy, since disabled buttons mean
  nothing to one. Rain's orb isn't steered. Nightwolf's shield sends nothing back. Sonya's leg grab and Stryker's
  baton toss show both fighters by themselves, without the donor's shared drawing.
* **Outfits** color the clothes of 25. Khameleon, Human Smoke and Noob Saibot wear grey and black, which has no hue to change.
* **No finishers**, Aggressor or moves of the running game.
* Some poses this game needs and the Trilogy lacks, such as climbing and pushing, are the closest that a fighter has.

## Recommendations

1. **Playtests.** An hour with each fighter tells more about cost and damage than any tool. All
   numbers are in `moves/*.json` of an installed character, and count the next time a stage opens.
2. **An editor**, as after SOUL I. With 28 examples the format is settled enough.
3. **A second `Cast`.** It would give morphs, a fighter as an enemy, and two players at once. The
   work is in [act.h](../../../absolute-zero/soul/act.h): one region of memory and one set of notes for each actor.
4. **The bosses' pictures**, if somebody wants them as enemies more than as players.
5. **Other games.** The reader of the donor is
   [extract.c](../../../absolute-zero/soul/extract.c) and the generator. A package doesn't know where it comes from.
