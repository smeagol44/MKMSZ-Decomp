# SOUL V: fidelity, everything else

SOUL IV compared the moves of the 28 imported fighters with the running Trilogy. This campaign worked through what it had left open, and
compared the rest in the same way: walking, blows, combos and shouts.

| Compared with the original | SOUL IV | SOUL V |
|---|---|---|
| Scenes of moves that are close | 222 of 339 | **279 of 339** |
| Moves that are close in every scene | 62 of 117 | **82 of 117** |
| Combo strings that agree blow by blow | 10 of 105 | **95 of 105** |
| Walks, stances, blows and jumps that are close | 160 of 672 | **251 of 672** |

Both columns come from the same comparison, that of this version. The last line stays low on purpose: [what stays this game's](#what-stays-this-games).

[Who can do what, and how closely](../../soul-characters.md) ·
[manual test](soul5-playtest.md) ·
[the format](../../soul.md) ·
[working notes](soul5-continuation.md) ·
[every scene of the moves](soul5/takes.tsv) ·
[every blow and combo](soul5/ordinary.tsv)

## Causes that many moves shared

| What was wrong | Cause | Now |
|---|---|---|
| Both Square Wave Punches, Teleport Stomp, the slams and other flights left their way near an enemy | Mythologies slows and pushes fighters apart whose bodies are close, also in the middle of a move | Not during a move or a flight that has its own way. [All enemies near the player are let be for that time](#bodies-that-are-close) |
| Enemies hit in the air fell at once | A stagger began on the ground | They slide on their level first and fall then, as there |
| Sindel hung still in the air | 32 dots up the floor below her was lost, which held her there | She sinks and rises. `steer` has words for it |
| Thunder, blasts and shouts sounded thin | Sounds of one tick replaced each other | They are one layered sound |
| Bursts, waves and clouds at a guard looked like those of a hit | One burst for both | `blocked_x`, `blocked_from`, `blocked_at` |
| Everybody walked and combined at Sub-Zero's pace | One table for everybody | `walk` for each fighter, phases and steps of the combos as recorded |
| Robots shouted like people | One set of voices for everybody | Voices are optional, and theirs is a swing |

The format has new words for all this ([soul.md](../../soul.md)). Nothing in the runtime names a fighter, and packages that don't use the words load and play as before.

### Bodies that are close

The game has one countdown for this (`separation_pause`, `0x802E83E0`). While it runs, `actor_separation_process` neither slows nor pushes the player and any of his enemies. Its own slides, throws and freezing blows set it too, for 30 steps and more.
SOUL sets it the same way, so this isn't only about the fighter who moves and the enemy he hits. Another enemy beside them can be passed in that time as well. Enemies never push each other through this process.

* **For how long:** SOUL renews it in each step of the move or the flight, to 2 steps at most. When a move is broken off or somebody lands early, the push is back 2 steps later. A longer value of the game's own is left alone.
* **Who:** nobody who plays without imported fighters. The game's own fighter never starts it.

A first version guessed the length of a flight when it began. In 15 of 702 scenes with two enemies the pause outlived an interrupted flight, by up to 70 steps. Mark's review asked for this case.
`roster_play around` tests it now, with two enemies near, with moves repeated, and at a wall and a ledge. It found three older mistakes besides, which SOUL IV on `main` has too. They are corrected:

| Move | What happened | Cause |
|---|---|---|
| Noob Saibot, Teleport Slam | On Wind he died as he landed | The fall was as fast as one into a pit, which that stage's watch takes for one |
| Noob Saibot, Teleport Slam | The enemy was gone, unhurt | He is held below the floor for a moment, and the game takes away who is far below its view |
| Stryker, Baton Toss | Next to a wall the enemy ended up behind it | Below the floor the game finds no walls |

## The three moves that weren't verified

They have recordings now, and each was wrong:

* **Reptile, Invisibility** lacked the shaking of the screen that comes with it.
* **Sindel, Fireball in the air** has the original's pictures, way and blast, and she drifts as she did.
* **Cyrax, Air Throw.** The original's command throws somebody in the air while Cyrax stands on the ground. Here every throw in the air begins in the air, so this one is an adaptation. What follows the grip is the original's: his poses, the enemy's way, the damage and the sounds.

## Differences that were called meant

SOUL IV had 25 of them. Each was looked at again. Some were none of this game's business and are gone. The most visible one was Kano's *Rising Cannonball*: it flew one low arc, and now takes the original's straight way up and down,
reaches an enemy as far away, and spins back from a hit or a guard. It still doesn't bounce around the screen.

[differences.json](../../../absolute-zero/soul/fighters/differences.json) has 35 entries now, 20 adapted and 15 open, for 35 of 117 moves. None is unverified. The matrix shows each beside its move.

**Adapted**, because this is another game: projectiles end at the edge of this game's screen, boxes are wider because its enemies are narrower, somebody who flies isn't stopped by the edge of the Trilogy's screen, and one blow is counted once.

**Open**, those that a player may notice:

| Move | Difference |
|---|---|
| Kitana and Sonya, Square Wave Punch | After a guard she ends 15 dots off and looks the other way for a third of a second |
| Classic Sub-Zero, Ice | On a guard at arm's length the pose lasts 4 steps longer |
| Classic Sub-Zero, Ground Ice | Somebody far away can still step into the puddle for 16 steps too long |
| Sektor, Homing Missile | Up to 19 dots off its curve |
| Shang Tsung, Volcanic Skulls | Hit up to 5 steps earlier |
| Noob Saibot, Disabler | Bounces off a guard 20 dots lower |
| Sindel, Scream | Other pictures of the waves, and one wave less at a guard |

The other seven are single sounds, pictures, or some dots where somebody lands.

## Blows, movement and combos

[record.py](../../../tools/trilogy/record.py) also plays stances, walking, running, ducking, guards, jumps, all blows on the ground, ducking and in the air, and every string of the original's combos, for each fighter.

* **Walking** has each fighter's own speed, both ways, and the original's footsteps. Smoke walks 6.4 dots in a step, Sheeva 4.8, Sub-Zero himself 4.4.
* **Blows on the ground** start, hit and end as in the original within the tolerances, high and low punches and kicks for all 28.
* **Blows out of a duck** hit in the original's step.
* **Combos** are pressed in the original's rhythm. A string agrees if each blow comes as many steps after the last one, within 3, all of them hit, and he comes back with the same pictures. Of the ten others, seven are
  recordings in which the original itself drops the string (Ermac 2, Jax 1 and 3, Kabal 8, Liu Kang 2, Mileena 2 and 5) and three end on another branch of it (Rain 2, Sektor 1, Sonya 6). All 105 connect in the running game.
  What a blow of a combo costs is this game's, so that isn't compared.

## What stays this game's

These differ for everybody, and are meant to. Its stages, pits and enemies are built for them, and Story, the Randomizer and saved replays rely on them.

| | Here | Trilogy |
|---|---|---|
| A jump, and one with a flip | 29 steps | 24 and 23, and 14 dots less high |
| Blows in the air | 1.5 steps later, and they hit until later in the jump | as the jump is |
| Turning in the air | He keeps looking the way he jumped | He turns when he has passed the enemy, so a kick behind him hits |
| Getting up after a blow out of a duck | 29 steps | 34 |
| Uppercut | He is free after 26 steps | After about 41, with a long pose. The enemy flies some 20 dots higher |
| Roundhouse | The enemy flies 130 dots | 154 |
| Running into somebody | He stops there | He pushes him along |
| Damage of ordinary blows, powers' cost and order, commands in place of Run and held buttons | this game's | its own |
| Swings, turns in the air and landings | this game's sounds, at the same places | its own |
| The arena's crowd | not there | cheers after big blows |

## Climbing, hanging, pickups and balance

All 28 fighters go through all of Mythologies' own places: ropes, ledges, posts, doors, levers, pickups. Their pictures were looked at side by side. Two mistakes were left. Cyrax, Sektor and Cyber Smoke flashed as x-rays while balancing, because two of the
pictures that were taken for balance show their skeleton. And the rope pictures of three fighters had bits of a leg that hung in the air, and specks. Both are gone, for every fighter that is imported.

## How a move is compared

As in [SOUL IV](soul4.md#how-a-move-is-compared), with the same tolerances. The comparison has learned some things:

* It follows a jumping enemy's own jump, so that a blow at him is judged at the same height.
* It hears each recording of a layered sound on its own, and takes any of several shouts for the one that chance chose.
* It keeps several explosions at one place apart.
* The edge of the Trilogy's screen stops whoever flies there. Here he may fly on, but not less far or the other way.
* A box may also be as wide as in the original, and not only wider by the 7 dots for this game's narrower enemies.

Is it milder than before? SOUL IV's fighters get 222 scenes from it, and 226 from their own. [control.py](../../../tools/trilogy/control.py) spoils moves on purpose: it rejects all 246 of them. In the first run it had accepted two. One was spoiled by only 7 dots. The other
was a gap: an enemy at the edge of the Trilogy's screen could fly the wrong way unnoticed. The gap is closed.

## Updates keep what you changed

*Update characters* brings the new versions, as [before](../../soul.md#update-import-again-and-delete). It was run from the folders that SOUL II, III and IV write, with changed, broken, own and packed characters among them. Changed packages of SOUL III and IV get the new files and
keep the owner's. Changed ones of SOUL II and earlier stay as they are, and the program says so.

## Checks

The images are private, so runs with a game are repeated locally.

| Check | Result |
|---|---|
| `compare.py` over all 28 | the table at the top |
| `control.py` over all 28 | 246 of 246 spoiled moves rejected, one worker and several the same |
| `roster_play moves`, `combos` ([records](soul5/moves.tsv)) | 117 moves start, 105 strings, 28 of 28 fighters |
| `roster_play places`, `rivals` | 28 of 28 each |
| `roster_play around`: 936 scenes with two enemies, a wall or a ledge, once to four times | 28 of 28. It rejects 10 moves of the build before these corrections |
| `roster_play random`, 28 fighters on 8 stages | 224 of 224 |
| [upgrade.py](../../../absolute-zero/tests/upgrade.py) from SOUL II, III and IV | 11 of 11, 13 of 13, 13 of 13 |
| `character_test`, the three updates and fighters in play with address and undefined behavior sanitizers | clean |
| CTest, whole application | 33 of 33 (another needs a graphics card and is skipped here) |

**The game without characters** is as before:

| Check | Result |
|---|---|
| Campaign, 37,376 steps | digest `7dc16d36`, 0 mismatches, 0 unproven |
| Temple, encounter, duel, live Temple | `b1087c80`, `f33831c0`, `6d82f43a`, `2c02fb00` |
| Original and native machine side by side (`lockstep`), four runs | 0 words differ outside of stacks |
| Campaign paths, stage paths, sounds, text | 70 cases, all stages, 70 placements, all stages, 0 failures |
| Randomizer sweep, 12 seeds, and 6 as in a multiworld | 0 failures |
| `tools/boundaries.py` | holds: Byward knows no game |

No matching source of the decompilation was touched.

## Limits

* **Close isn't equal.** The tolerances are the claim, for the scenes that were recorded and against one opponent who stands, guards, ducks or jumps. With two enemies, at walls and at ledges only the rules above were tested, not the likeness. Nobody has played this by hand yet with a display, sound, a gamepad or a Steam Deck.
  The [manual test](soul5-playtest.md) says where to look first.
* The original ran in an emulator, not on a console.
* Not compared: smoke and sparks made of many pieces, and body colors that change during a move (Jade, Rayden, Sonya, Khameleon).
* Walking speeds changed for all 28, so jumps over pits begin from other places than with SOUL IV. All stages' own places were tried, but whole campaigns weren't.
* The limits of [SOUL II](soul2.md#limits) and [III](soul3.md#limits) about morphs, the two bosses and the stand-in still hold.
