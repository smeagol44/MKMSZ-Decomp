# SOUL IV: fidelity

SOUL II and III showed that every move of the 28 imported fighters starts, hits and ends. This campaign asked whether it does so as in the original. The Trilogy
itself is the reference now: it runs without a window, gets the same commands, and every tick of its fighters, hitboxes,
projectiles and sounds is noted and laid beside Absolute Zero.

Of 114 compared moves, 60 are close in every take and 89 show the same pictures at the same time. What still
differs is written down for each move, apart for *meant*, *open* and *unverified*.

[Who can do what, and how closely](../../soul-characters.md) ·
[manual test](soul4-playtest.md) ·
[the format](../../soul.md) ·
[working notes](soul4-continuation.md) ·
[every take](soul4/takes.tsv)

## Causes that all fighters shared

| What was wrong | Cause | Now |
|---|---|---|
| Moves were too fast, too slow or skipped pictures | They were written by hand from the scripts' lists of pictures, at one pace. The Trilogy counts 60 ticks in a second and changes the pace inside a move | `motion`, a step of a program that says for each tick which picture is shown and how he moves. A tool writes it from the recording |
| Jumps, kicks and flights took other ways | One `leap` with one speed stood for curves with several | The same: speed and pull for each tick, checked against the way in the recording |
| Blows hit too early, too late or too far | The time of a strike was guessed from a picture | Box, first tick and duration come from the original's own test of the strike |
| Enemies flew the wrong way or stood where they should have been thrown | A few general reactions stood for all | Reactions measured for each move, and `led`: the enemy is put where he was at each tick |
| Projectiles started in another place, flew too fast, burst elsewhere and stopped at a guard | Speeds and places were estimates | Start, speed for each step, pictures, place of the blast, and what a guard does to it: fly on, bounce off, burst |
| Sounds were missing or came at the wrong time | Only the first sound of a move was known | Every sound of a move, its projectiles and its victims, at its tick. `pitch` for recordings that the Trilogy plays higher |
| Shadows, fire, blasts and trails were missing | No place in the format | Effects with a place, afterimages that follow, bodies that aren't drawn |
| Everybody punched and kicked with Sub-Zero's reach and stood at his pace | One table for everybody | `strikes` and `stance_rate` for each fighter, and kicks that reach their blow as fast as the original's |
| Throws in the air all looked like Sub-Zero's | They used the game's own | Each fighter's own throw, with his pictures and the enemy's way |
| Spinning projectiles froze on one picture | A flight that ended at the edge of the screen wasn't recognized as going round | It is |

Everything is data in the packages. Nothing in the runtime names a fighter. [soul.md](../../soul.md#motion) has the new words, and packages made for older versions load as before.

## How a move is compared

[record.py](../../../tools/trilogy/record.py) plays each move in the original against somebody who stands near, who stands far away and who guards, with some more scenes for moves that need them: an enemy
in the air, one who ducks, a second press. [compare.py](../../../tools/trilogy/compare.py) plays the same scene in Absolute Zero, at the same distance, and reports a take as close only if all of this holds.
A step is a thirtieth of a second, two ticks of the Trilogy.

| Measured | Tolerance |
|---|---|
| From the end of the command to the beginning of the move | 1 step |
| Length of the move | 2 steps, 3 for a move that leaves him in his stance |
| His way, at every step | 8 dots, or 12 in reach of an enemy |
| His picture, at every step, within a step | 8 % may differ, or one |
| Where he looks | 8 % of the steps may differ, or one |
| Beginning of a strike / its end | 1.5 / 2.5 steps |
| Hitbox, corrected for the enemies' width in each game | 3 dots. In reach of an enemy only if it was there for more than 3 ticks |
| Damage / when it counts | equal / 2.5 steps |
| When the enemy reacts / his way, unless he guards | 2 steps / 12 dots in 85 % of the steps, within two steps |
| Number of projectiles / their start, way and pictures / how long they are seen | equal / 1 step, 8 dots, 10 % or one / 3 steps and 15 % |
| Each sound of the move, by recording | 2 steps |

The beginning, the strike, the reaction and the end of each take stand side by side in [takes.tsv](soul4/takes.tsv), which has numbers only and nothing of the games. The recordings themselves and the states of the emulator stay on the
machine that made them.

**Does it notice mistakes?** [control.py](../../../tools/trilogy/control.py) takes the moves that count as close and spoils each in one way: six steps later, facing backwards, twice the damage, the
enemy flying to the other side. All 192 spoiled moves still start, run and end, so the older test accepts them. The comparison rejects all 192. One worker and several give the same result.

**What it can't notice** is a scene that shows too little. Rayden's Shocker first counted as equal while it touched nobody, because the enemy stood out of reach in both games.
The older test, which asks for damage, told on it. It was recorded again up close, and no other move had lost its blow. So both kinds of test are needed.

`tests/host/test_trilogy_compare.py` repeats the idea with made-up takes in CI, without a game.

## Meant and open differences

[The table of characters](../../soul-characters.md) lists them for each move; they are kept in [differences.json](../../../absolute-zero/soul/fighters/differences.json).

**Meant**, because this is another game:

* Damage of ordinary blows, ordinary reactions, jumps, walking and running stay the game's. Its enemies and stages are built for them.
* Cost and order of the powers stay the game's, and so do the commands that replace Run and held buttons.
* Bodies don't push each other here, and enemies near the player are slowed in the air. Some of them land up to 30 dots elsewhere.
* Strikes are widened by 7 dots on each side, because the enemies here are narrower. They touch at the same distance as in the original.
* Projectiles end at the edge of this game's screen, and nothing comes in from the other side unless a move is about that.
* Kano's Rising Cannonball flies one arc. In the Trilogy it bounces off the edges of the screen.

**Open.** 29 moves have a difference that isn't solved. Most are small, such as a sound, some steps or some dots. The ones that a player may notice:

| Move | Difference |
|---|---|
| Classic Sub-Zero, Ice and Ground Ice | At arm's length the ice has no flight. The puddle can be stepped into three steps early |
| Cyrax, Net | An enemy in it stands still at once instead of being drawn up |
| Kano, Choke | The enemy hangs 25 dots off, and a blocked grip ends early |
| Kitana and Sonya, Square Wave Punch | 24 dots off its way near an enemy |
| Rain, Lightning | He recovers earlier after a guard |
| Sindel, Flight and Scream | Doesn't sink and rise while she hovers. Some waves differ |
| Sektor, Homing Missile | Its curve is up to 15 dots off |

**Unverified.** Cyrax's air throw couldn't be started in the original by a tape. Reptile's invisibility and Sindel's fireball in the air weren't recorded. Also not compared: smoke and sparks made of many
pieces, body colors that change during a move (Jade, Rayden, Sonya, Khameleon), and anything against an enemy who does something else than stand, guard, duck or jump.

## Updates keep what you changed

A changed fighter was never updated before. Now an update brings the corrected files and keeps the owner's: [how](../../soul.md#update-import-again-and-delete). The old package stays complete in
`characters-kept`. If a file can't be read or written or memory runs out, there is no update and the package stays as it was. It works for packages of SOUL III and later, which the program knows file by file. Changed ones of SOUL I and II stay as they are and say so.

## Checks

The images are private, so runs with a game are repeated locally.

| Check | Result |
|---|---|
| `compare.py` over all 28 | 226 of 339 takes close, 60 of 114 moves in every take |
| `control.py` over all 28 | 192 of 192 spoiled moves rejected, one worker and several the same |
| `roster_play moves`, `combos` | 117 moves start, 105 strings, 28 of 28 fighters |
| `roster_play places`, `rivals` | 28 of 28 each |
| `roster_play random`, 28 fighters on 8 stages | 224 of 224 |
| [upgrade.py](../../../absolute-zero/tests/upgrade.py) from the tools of SOUL II and III, with changed, broken, own and packed characters | 11 of 11 and 13 of 13 |
| The same two updates and `character_test` with address and undefined behavior sanitizers | clean. Review had found that merging files without spaces wrote past the end of its memory. A test repeats that, fails on the old code, and runs under the sanitizer in CI |
| CTest, whole application | 31 of 31 (one needs a graphics card and is skipped here) |

**The game without characters** is as before:

| Check | Result |
|---|---|
| Campaign, 37,376 steps | digest `7dc16d36`, 0 mismatches, 0 unproven |
| Temple, encounter, duel, live Temple | `b1087c80`, `f33831c0`, `6d82f43a`, `2c02fb00` |
| Original and native machine side by side (`lockstep`) | 0 words differ outside of stacks |
| Campaign paths, stage paths, sounds | 70 cases, all stages, 70 placements, 0 failures |
| Randomizer sweep, 12 seeds | 0 failures |
| `tools/boundaries.py` | holds: Byward knows no game |

## Limits

* **Close isn't equal.** The tolerances above are the claim, for the scenes that were recorded and against one opponent. Nobody has played this by hand yet with a display, sound, a gamepad or a Steam Deck.
  The [manual test](soul4-playtest.md) says where to look first.
* The original ran in an emulator, not on a console.
* Balance over a whole campaign wasn't looked at beyond the damage of each move.
* The limits of [SOUL II](soul2.md#limits) and [III](soul3.md#limits) about morphs, the two bosses and the stand-in still hold.
