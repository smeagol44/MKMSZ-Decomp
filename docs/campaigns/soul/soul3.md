# SOUL III: groundwork

Imported fighters now stand, pick up, climb, hang and die as they should, in all 28 bodies. They can be
deleted, imported again and updated from the menus. And a second fighter with a body of his own is in the game
at the same time, as the first step to morphs, opponents and more players.

[Ropes, ledges and other made poses](../../soul-poses.md) ·
[several fighters: investigation and roadmap](../../soul-instances.md) ·
[the format](../../soul.md) ·
[working notes](soul3-continuation.md) ·
[playing](../../../absolute-zero/RUN.md#other-fighters)

## What was wrong

| Seen in play | Cause | Now |
|---|---|---|
| Jax and Sheeva stand in the ground, ninjas float | The Trilogy keeps for each fighter how far his place is above the ground (16 bits each at `0xA3620` of its image). The import ignored it and used Sub-Zero's 119 for all. Jax was 13 dots low, the ninjas 3 high | `ground` in `character.json`. Strikes, projectiles, effects and the ledge follow it |
| Fighters look wrongly scaled | They aren't. Both games draw their pictures at the same scale, and so does the import. Sunk feet made them look small | Unchanged. Proportions between fighters are the Trilogy's |
| Jax's pickup shows unrelated pictures and an empty one | The game plays that script forwards, then backwards until it meets a 0. The imported script had none before it, so it ran on into whatever lay there. All 28 did it, Jax's neighbors were the most visible | Every script lies between two end marks. The pickup is the low punch, as established before |
| Ropes are broken, with garbage on the screen | Two causes. The scripts of ropes and ledges belong to the stage and still showed Sub-Zero or a wrong pose. And each rope picture has a second actor, his leg behind the rope, with a small place in the texture memory: a whole body there overwrites other textures | [Pictures made from the fighter's own](../../soul-poses.md), and an empty one for the second actor |
| Installed characters can't be deleted or imported again | There was no such function. An import left everything alone that existed | See [Managing characters](#managing-characters) |

Found on the way, by looking at everything that a fighter does:

| Finding | Now |
|---|---|
| Hits on a rope, spikes, thrown poses and others showed Sub-Zero for some pictures | Each known picture of his in the game's own scripts maps to the fighter's picture for that state |
| Ten fighters hung in the air after a death while standing | They lie down |
| Whoever was frozen had Sub-Zero's or the wrong ice colors | The ice is made from the lightness of his own colors |
| The program stopped when a character with a single blocking picture stopped blocking, since SOUL I. The example character is one | Fixed for every package |
| In Temple the player met himself in yellow, because Scorpion has no pictures of his own there | Scorpion is himself, in the opening and in the fight |

## Managing characters

Extras, S.O.U.L., Manage characters:

* **Delete** and **Import again** for each character, with a question first.
* **Update** for all when packages are from an older version. This is the way from SOUL II, whose packages need it for these corrections.
* **Changed characters are safe.** A package keeps a digest of what the import wrote. Whoever was edited isn't updated along with the others. If he is deleted or
  imported again on purpose, the edited folder moves to `characters-kept`. The same goes for characters that didn't come from an import at all. For the packages of SOUL I and II, which
  have no digest yet, the application knows what those versions wrote.
* **A failure changes nothing.** If a file is open elsewhere or a folder can't be written, every package goes back to where it was.
* **Saves stay.** A story or a run with a deleted character keeps its progress and the menu says who is missing. Importing him brings him back.

## Two fighters at once

*Scorpion in Temple*, in the settings of both modes, takes any installed character. He has his own region of memory, file, pictures,
scripts, falls, colors and ice. He fights with the game's own Scorpion's decisions, and has no special moves or sounds yet. The
[investigation](../../soul-instances.md) covers the areas of the brief one by one, with the evidence for each, and recommends an order:

1. Independent bodies. **Done here.**
2. Moves, notes and strikes with an owner.
3. Shang Tsung's morphs, and imported fighters as enemies and bosses.
4. A second player on the same screen.
5. The same over a network. Going back in time, which that needs, was tried here with the present game: a run that goes back seven
   steps every seven steps ends with the same 8 MB as one that never does.

## Before and after

The same packages, imported by SOUL II, and the ones after *Update characters*. Pictures are listed as they were shown while picking something up. *Feet* is
the lowest dot of the stance below the ground line, where the game's Sub-Zero has -3.

| Fighter | | Pickup | Feet |
|---|---|---|---|
| Jax | before | low-punch 1, 2, 3, 2, 1, then a picture of Sub-Zero, duck-low-kick-3, duck-turn-1, duck-1, another of Sub-Zero, stance-1, throw-7 | 11 |
| | after | low-punch 1, 2, 3, 2, 1 | -2 |
| Sheeva | before | low-punch 1, 2, 3, 2, 1, then the program stops with an error | 11 |
| | after | low-punch 1, 2, 3, 2, 1 | -2 |
| Scorpion | before | high-punch-1, low-punch 1, 2, 1, high-punch-1, then the program stops with an error | -6 |
| | after | high-punch-1, low-punch 1, 2, 1, high-punch-1 | -3 |

[places.tsv](soul3/places.tsv) has this for all 28: every picture shown at the pickup, on the rope, on the ledge and on the post, in order, how many dots he was
away from where Sub-Zero does the same (0 for most, 6 at most), and the lowest dot of the pictures that he stands and picks up with (-4 to 1).

## Checks

The images are private, so runs with a game are repeated locally.

| Check | Result |
|---|---|
| `roster_play places`: pickup, rope, ledge and post against Sub-Zero with the same input | 28 of 28 |
| `roster_play moves`: every special move | 28 of 28, 117 moves |
| `roster_play combos`: every string | 28 of 28, 105 strings |
| `roster_play rivals`: 5,000 steps of random fighting with somebody else as Scorpion | 28 of 28 |
| `roster_play random`: 28 fighters on 8 stages, 1,500 steps each | 224 of 224 |
| Made pictures against the research's own script | 252 of 252 equal |
| Update of a SOUL II installation in the application's menus, with a changed Kano, an own character without `ground`, a story save with Scorpion and another save with Sheeva in the Randomizer | 27 renewed, equal to a fresh import. Kano and the own one keep every byte, both saves too, and both modes still have their fighter. No id is there twice |
| A replacement that fails at each step, with a blocked folder and with a failing last step (in `character_test`) | ids, bytes and the list stay as they were |
| The example character, which has no `ground`, in random play on eight stages | 8 of 8 |
| [upgrade.py](../../../absolute-zero/tests/upgrade.py), from the tools of SOUL I and of SOUL II | 11 of 11 each |
| *Scorpion in Temple* set to Cyber Smoke in the application's menus, story started with Kano | both stand in the opening as themselves |
| Address and undefined behavior sanitizers | 28 pairs of fighters and all places in play, random play on three stages, and 300 packages damaged on purpose. Two findings, both fixed: a pose plan with absurd numbers, and a pointer that a menu text made and never used |

**The game without characters** is as before:

| Check | Result |
|---|---|
| Campaign, 37,376 steps | digest `7dc16d36`, 0 mismatches, 0 unproven |
| Temple, encounter, duel, live Temple | `b1087c80`, `f33831c0`, `6d82f43a`, `2c02fb00` |
| Original and native machine side by side through the campaign (`lockstep`) | 0 words differ outside of stacks |
| Campaign paths, stage paths, sounds | 70 cases, all stages, 70 placements, 0 failures |
| Randomizer sweep, 12 seeds | 0 failures |
| CTest, whole application | 30 of 30. None needs a game |
| Window test and menu tour with the installed program | passes |
| `tools/boundaries.py` | holds: Byward knows no game |

`roster_play` doesn't only ask whether a run survives. It fails if the player or the stand-in ever shows a picture that isn't his.
Contact sheets of these situations were looked at too: standing side by side, pickup, rope, ledge, post, spikes, deaths, ice, the opening.

## Limits

* **Nobody has played it by hand yet**, on a real display, with sound, a gamepad or a Steam Deck. The checks
  above are made by tools and pictures of single steps.
* **The made poses are made.** Sheeva's and the robots' climbing looks busy, and nobody's ledge has more than three pictures. They are PNG files that anybody can
  repaint.
* **Changed characters don't get the corrections by themselves.** Import such a one again, and take the changes over from `characters-kept`.
* **The stand-in** has no special moves, combos or sounds, and only Temple's Scorpion can be replaced.
* **Long random fights** without healing can end with `unproven 1`, in `continue_panel_run`, when the last life is lost. The game itself does the same without any
  character, on main too. The tool counts it, the player doesn't notice it.
* The limits of [SOUL II](soul2.md#limits) about morphs, the two bosses and balance still hold.
