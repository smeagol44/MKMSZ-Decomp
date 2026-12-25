# Characters from the Trilogy

Everybody that [SOUL](soul.md) takes out of an owner's Mortal Kombat Trilogy image
(N64, USA, Rev. 2). One import installs all of them. This page is written by
[matrix.py](../absolute-zero/soul/fighters/matrix.py) from the definitions, so the
moves and commands are the ones that the game uses.

**What the marks mean**

| Mark | Meaning |
|---|---|
| Full | All of his special moves are in, as in the Trilogy's list of moves. Differences are in the notes. |
| Partial | He is complete to play, but the named move is missing |
| Loads | `soul extract` and `soul check` accept him. That alone says nothing about his moves |
| Implemented, 4 | Special moves that he has here |
| Runs, 4 / 3 | Seen to start in the running game / seen to damage the first enemy. That alone doesn't say that a move is right |
| Behaves, 3 of 4 | Moves that go as in the original in every take that was compared: length, way, facing, blow, hitbox, damage, the enemy's way, projectiles and sounds, each within a small tolerance |
| Looks, 4 of 4 | Moves that show the same pictures at the same time in every take, his own and those of projectiles |
| Not compared | Moves without a recording of the original. Nobody knows how close they are |
| Combos, 3 / 3 | Strings / seen to hit with every press |

**What everybody has:** his own pictures for all states of the game's player, with up to
31 colors; punches, kicks, uppercut, sweep, roundhouse, jump attacks and a throw; his own combos
from the Trilogy; his voices and the sounds of his moves; an icon, a help text and a
command for each move; other colors for the clothes; and the powers of the game that unlock his moves one
by one, in the story and in the Randomizer.

**What nobody has:** fatalities and other finishers, Aggressor, Brutalities, and moves
of the running game. This game has no place for them. Damage follows this game's scale.

**How it was compared.** The original game ran in an emulator with the same commands. Every tick of its fighter,
enemy, projectiles, hitboxes and sounds was recorded, once with the enemy near, once far away and once on
guard. The same moves were recorded here and laid beside it
([how](campaigns/soul/soul4.md#how-a-move-is-compared), [every take](campaigns/soul/soul4/takes.tsv)). *Meant* marks a difference that this game asks for, *open* one that
isn't solved. Smaller parts of effects, such as smoke and sparks of many pieces, are not compared at all.

## Overview

| Character | Special moves | Implemented | Runs | Behaves | Looks | Not compared | Combos | Notes |
|---|---|---:|---:|---:|---:|---:|---:|---|
| [Baraka](#baraka) | Full | 4 | 4 / 4 | 3 of 4 | 4 of 4 | 0 | 3 / 3 | Blade Spin has a command of its own, since Run is taken. |
| [Classic Sub-Zero](#classic-sub-zero) | Full | 2 | 2 / 0 | 0 of 2 | 0 of 2 | 0 | 3 / 3 | His slide is the game's own. |
| [Cyber Smoke](#cyber-smoke) | Full | 4 | 4 / 3 | 3 of 4 | 4 of 4 | 0 | 4 / 4 |  |
| [Cyrax](#cyrax) | Full | 5 | 5 / 3 | 2 of 4 | 2 of 4 | 1 | 3 / 3 | The teleport and the air throw have commands without Run and directions. |
| [Ermac](#ermac) | Full | 3 | 3 / 3 | 2 of 3 | 3 of 3 | 0 | 4 / 4 |  |
| [Jade](#jade) | Full | 6 | 6 / 5 | 2 of 6 | 2 of 6 | 0 | 3 / 3 |  |
| [Jax](#jax) | Full | 6 | 6 / 6 | 3 of 6 | 5 of 6 | 0 | 3 / 3 | Ground Pound has a command in place of a held button. |
| [Johnny Cage](#johnny-cage) | Full | 5 | 5 / 5 | 5 of 5 | 5 of 5 | 0 | 2 / 2 |  |
| [Kabal](#kabal) | Full | 4 | 4 / 4 | 1 of 4 | 2 of 4 | 0 | 8 / 8 | Ground Saw has a command without Run. The dash leaves the enemy spinning. |
| [Kano](#kano) | Full | 6 | 6 / 6 | 3 of 6 | 3 of 6 | 0 | 6 / 6 | Both Cannonballs have commands in place of held buttons. |
| [Khameleon](#khameleon) | Full | 5 | 5 / 4 | 3 of 5 | 5 of 5 | 0 | 2 / 2 | Has moves of Kitana and Mileena at the same time. In the Trilogy she changes between them. Her grey clothes stay grey with every outfit. |
| [Kitana](#kitana) | Full | 4 | 4 / 3 | 2 of 4 | 3 of 4 | 0 | 2 / 2 |  |
| [Kung Lao](#kung-lao) | Full | 4 | 4 / 3 | 2 of 4 | 3 of 4 | 0 | 3 / 3 | The spin has a command in place of repeated Run. |
| [Liu Kang](#liu-kang) | Full | 5 | 5 / 5 | 1 of 5 | 4 of 5 | 0 | 4 / 4 | Bicycle Kick has a command in place of a held button. |
| [Mileena](#mileena) | Full | 3 | 3 / 3 | 1 of 3 | 3 of 3 | 0 | 5 / 5 |  |
| [Nightwolf](#nightwolf) | Full | 5 | 5 / 4 | 5 of 5 | 5 of 5 | 0 | 3 / 3 | Spirit Shield keeps everything off him. It doesn't send projectiles back. |
| [Noob Saibot](#noob-saibot) | Full | 3 | 3 / 3 | 0 of 3 | 2 of 3 | 0 | 2 / 2 | The cloud holds an enemy. Disabled buttons would mean nothing to this game's enemies. He stays black with every outfit. |
| [Rain](#rain) | Full | 3 | 3 / 3 | 0 of 3 | 1 of 3 | 0 | 3 / 3 | The orb carries an enemy up and drops him. It isn't steered. |
| [Rayden](#rayden) | Full | 5 | 5 / 4 | 2 of 5 | 3 of 5 | 0 | 3 / 3 |  |
| [Reptile](#reptile) | Full | 5 | 5 / 4 | 1 of 4 | 3 of 4 | 1 | 3 / 3 |  |
| [Scorpion](#scorpion) | Full | 3 | 3 / 3 | 2 of 3 | 3 of 3 | 0 | 3 / 3 |  |
| [Sektor](#sektor) | Full | 4 | 4 / 4 | 2 of 4 | 2 of 4 | 0 | 4 / 4 |  |
| [Shang Tsung](#shang-tsung) | Partial | 4 | 4 / 4 | 1 of 4 | 2 of 4 | 0 | 3 / 3 | Missing: morphs into others. One character is loaded at a time. The eruption comes out where the enemy stands. |
| [Sheeva](#sheeva) | Full | 3 | 3 / 3 | 2 of 3 | 3 of 3 | 0 | 5 / 5 |  |
| [Sindel](#sindel) | Full | 4 | 4 / 3 | 1 of 3 | 1 of 3 | 1 | 5 / 5 | Flight ends by itself or with a second press. |
| [Human Smoke](#smoke) | Full | 3 | 3 / 3 | 2 of 3 | 3 of 3 | 0 | 5 / 5 | His clothes are grey, so the outfit setting doesn't show. |
| [Sonya](#sonya) | Full | 4 | 4 / 4 | 2 of 4 | 4 of 4 | 0 | 7 / 7 | Leg Grab throws the enemy without the pair of them drawn together. |
| [Stryker](#stryker) | Full | 5 | 5 / 5 | 4 of 5 | 5 of 5 | 0 | 4 / 4 | Baton Toss throws the enemy without the pair of them drawn together. |

28 characters, 117 special moves, 27 characters full. Of 114 moves that were compared, 57 behave as in the original in every take and 85 show the same pictures.

**Not in:** Motaro and Shao Kahn. Their pictures are packed in another way than those of the
fighters, and neither has the poses that a player of this game needs, such as ducking
or being thrown. The two hidden entries 28 and 29 of the Trilogy's list repeat others.

**Checked for each of them** in the running game: every special move with an enemy, every combo until its last
hit, the places of the game (rope, ledge, post, pickup), and eight stages with random input. The
[report](campaigns/soul/soul4.md) has the numbers, and the records are [moves.tsv](campaigns/soul/soul4/moves.tsv),
[combos.tsv](campaigns/soul/soul4/combos.tsv) and [takes.tsv](campaigns/soul/soul4/takes.tsv). Nobody has played whole campaigns
with all of them yet, and balance is a first guess.

## Moves

F, B, U and D are forward, back, up and down, one after the other. HP, LP, HK and LK are the punches and kicks.
*In the running game* has the health that the first enemy of Temple lost. Moves without damage are ice, nets, teleports, shields, invisibility, flight and lifts.

<a id="baraka"></a>

### Baraka

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Blade Spark | D, B + HP | Ice Blast | hits, 24 | the same in every take |
| Blade Fury | B, B, B + LP | Ice Shatter | hits, 40 | the same in every take |
| Blade Spin | F, D, F + HK | Polar Blast | hits, 16 | 1 of 3 takes the same. Meant: the Trilogy counts 16 and 1 health for one blow, here it is one blow of 17 |
| Blade Swipe | B, B + HP | Directional Ice | hits, 22 | the same in every take |

<a id="classic-sub-zero"></a>

### Classic Sub-Zero

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Ice Blast | D, F + LP | Ice Blast | starts, does no damage | 0 of 3 takes the same. Open: at arm's length the ice has no flight of its own, and the pose after a throw at nobody lasts 7 steps longer |
| Ground Ice | D, B + LK | Directional Ice | starts, does no damage | 0 of 3 takes the same. Open: the puddle can be stepped into three steps too early and reaches higher |

<a id="cyber-smoke"></a>

### Cyber Smoke

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Spear | B, B + LP | Ice Blast | hits, 8 | 2 of 4 takes the same. Open: ends 3 steps later |
| Teleport Uppercut | F, F + LK, also in the air | Directional Ice | hits, 16 | the same in every take |
| Invisibility | U, U + Run while Block is held | Air Ice Blast | starts, does no damage | the same in every take |
| Air Throw | Block, in the air | Ice Clone | hits, 32 | the same in every take |

<a id="cyrax"></a>

### Cyrax

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Energy Net | B, B + LK | Ice Blast | starts, does no damage | 0 of 3 takes the same. Open: the net catches in a taller box. An enemy in it stands still at once instead of being drawn up |
| Bomb | F, F + HK | Ice Clone | hits, 18 | 2 of 3 takes the same. Meant: the blast reaches a little farther on both sides, because this game's enemies are narrower |
| Far Bomb | B, B, F + HK | Ice Shatter | hits, 18 | the same in every take |
| Implosion Teleport | F, D + LP | Directional Ice | starts, does no damage | the same in every take |
| Air Throw | Block, in the air | Air Ice Blast | hits, 32 | not compared. Could not be started in the original with an input tape, so nothing was compared |

<a id="ermac"></a>

### Ermac

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Fireball | D, B + LP | Ice Blast | hits, 20 | the same in every take |
| Teleport Punch | D, B + HP | Directional Ice | hits, 15 | the same in every take |
| Telekinetic Slam | B, D, B + HK | Ice Shatter | hits, 9 | 2 of 3 takes the same. Meant: the enemy lands 26 dots farther away: in the Trilogy the two bodies push each other |

<a id="jade"></a>

### Jade

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Razor-Rang | B, F + LP | Ice Blast | hits, 20 | 2 of 3 takes the same. Open: three pictures of the boomerang differ when it is blocked |
| High Razor-Rang | B, F + HP | Air Ice Blast | hits, 20 | 2 of 3 takes the same. Open: three pictures of the boomerang differ when it is blocked |
| Low Razor-Rang | B, F + LK | Ice Clone | hits, 20 | 2 of 3 takes the same. Open: three pictures of the boomerang differ when it is blocked |
| Returning Razor-Rang | B, B, F + LP | Ice Shatter | hits, 20 | 2 of 3 takes the same. Open: three pictures of the boomerang differ when it is blocked |
| Shadow Kick | D, F + LK | Directional Ice | hits, 19 | the same in every take |
| Shadow Glow | B, F + HK | Polar Blast | starts, does no damage | the same in every take |

<a id="jax"></a>

### Jax

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Missile | B, F + HP | Ice Blast | hits, 16 | the same in every take |
| Double Missile | F, F, B, B + HP | Air Ice Blast | hits, 32 | 0 of 3 takes the same. Meant: he slides back freely, where the edge of the Trilogy's screen stops him, and missiles end at the edge of this game's screen |
| Gotcha Grab | F, F + LP | Ice Clone | hits, 4 | 2 of 3 takes the same. Meant: the enemy is held 21 dots nearer, because bodies don't push each other here |
| Dash Punch | F, F + HK | Directional Ice | hits, 20 | the same in every take |
| Ground Pound | D, D + LK | Ice Shatter | hits, 16 | the same in every take |
| Backbreaker | Block, in the air | Super Slide | hits, 32 | 0 of 1 takes the same. Open: starts from a higher point, so the enemy takes another way down |

<a id="johnny-cage"></a>

### Johnny Cage

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| High Shadow Bolt | F, D, B + HP | Ice Blast | hits, 21 | the same in every take |
| Low Shadow Bolt | B, D, F + LP | Air Ice Blast | hits, 21 | the same in every take |
| Shadow Uppercut | B, D, B + HP | Ice Shatter | hits, 29 | the same in every take |
| Shadow Kick | B, F + LK | Directional Ice | hits, 16 | the same in every take |
| Red Shadow Kick | B, B, F + HK | Super Slide | hits, 24 | the same in every take |

<a id="kabal"></a>

### Kabal

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Plasma Burst | B, B + HP | Ice Blast | hits, 23 | the same in every take |
| Air Plasma Burst | B, B + HP, in the air | Air Ice Blast | hits, 23 | 0 of 3 takes the same. Meant: this game slows whoever flies close to an enemy, so his way near him differs |
| Nomad Dash | B, F + LK | Directional Ice | hits, 2 | 2 of 3 takes the same. Meant: a guard is touched 5 steps earlier, because he may come closer |
| Ground Saw | B, B, B + HK | Ice Clone | hits, 18 | 0 of 3 takes the same. Open: after it has hit, the saw is up to 38 dots away from its way in the Trilogy |

<a id="kano"></a>

### Kano

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Knife Throw | D, B + HP | Ice Blast | hits, 19 | 2 of 3 takes the same. Open: a blocked knife falls in another place |
| Blade Swipe | D, F + HP | Ice Shatter | hits, 26 | the same in every take |
| Choke | D, F + LP | Ice Clone | hits, 8 | 1 of 3 takes the same. Open: the enemy hangs 25 dots off, and a blocked grip ends 7 steps early |
| Cannonball | F, D, F + HK | Super Slide | hits, 24 | the same in every take |
| Rising Cannonball | F, D, F + LK | Directional Ice | hits, 24 | 0 of 3 takes the same. Meant: in the Trilogy he bounces off the edges and the top of the screen until he hits. Here he flies one arc toward the enemy |
| Air Throw | Block, in the air | Air Ice Blast | hits, 32 | the same in every take |

<a id="khameleon"></a>

### Khameleon

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Fan Throw | F, F + HP+LP | Ice Blast | hits, 22 | the same in every take |
| Sai Blast | hold and release HP | Ice Blast | hits, 24 | the same in every take |
| Teleport Kick | F, F + LK | Directional Ice | hits, 16 | 2 of 3 takes the same. Open: comes down 10 dots off when the enemy is far away |
| Ball Roll | B, B, D + HK | Super Slide | hits, 16 | 2 of 3 takes the same. Meant: against somebody at the far end of the screen the way is 19 dots shorter |
| Fan Lift | B, B, B + HP | Ice Shatter | starts, does no damage | the same in every take |

<a id="kitana"></a>

### Kitana

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Fan Throw | F, F + HP+LP | Ice Blast | hits, 22 | the same in every take |
| Air Fan | F, F + HP, in the air | Air Ice Blast | hits, 22 | 1 of 3 takes the same. Meant: hits a near enemy at once, below the flight that the Trilogy's fan takes |
| Fan Lift | B, B, B + HP | Ice Shatter | starts, does no damage | the same in every take |
| Square Wave Punch | D, B + HP | Directional Ice | hits, 27 | 1 of 3 takes the same. Open: 24 dots off its way near the enemy, and she looks the other way after a guard |

<a id="kung-lao"></a>

### Kung Lao

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Hat Throw | B, F + LP | Ice Blast | hits, 20 | 1 of 3 takes the same. Meant: can't be steered, as nobody holds a direction in the recording. After a hit it comes back up to 60 dots off |
| Dive Kick | D + HK, in the air | Super Slide | hits, 15 | 2 of 3 takes the same. Open: 8 dots off its way when nobody is hit |
| Teleport | D, U | Directional Ice | starts, does no damage | the same in every take |
| Whirlwind Spin | F, D, F + HP | Ice Shatter | hits, 22 | the same in every take |

<a id="liu-kang"></a>

### Liu Kang

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| High Fireball | F, F + HP | Ice Blast | hits, 22 | 2 of 3 takes the same. Open: against somebody who ducks a second ball is counted, and the sound of a miss is missing |
| Low Fireball | F, F + LP | Ice Clone | hits, 22 | 0 of 3 takes the same. Open: the pose lasts 3 steps longer, and a far enemy is hit 5 steps later |
| Air Fireball | F, F + HP, in the air | Air Ice Blast | hits, 22 | 1 of 3 takes the same. Open: hits up to 3 steps earlier and the pose lasts 3 steps longer |
| Flying Kick | F, F + HK | Directional Ice | hits, 23 | the same in every take |
| Bicycle Kick | B, F + LK | Super Slide | hits, 27 | 1 of 3 takes the same. Meant: the enemy flies 26 dots less far, because this game slows him near the player |

<a id="mileena"></a>

### Mileena

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Sai Blast | hold and release HP | Ice Blast | hits, 24 | the same in every take |
| Teleport Kick | F, F + LK | Directional Ice | hits, 16 | 2 of 3 takes the same. Open: comes down 10 dots off when the enemy is far away |
| Ball Roll | B, B, D + HK | Super Slide | hits, 16 | 2 of 3 takes the same. Meant: against somebody at the far end of the screen the way is 19 dots shorter |

<a id="nightwolf"></a>

### Nightwolf

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Arrow | D, B + LP | Ice Blast | hits, 16 | the same in every take |
| Hatchet Uppercut | D, F + HP | Ice Shatter | hits, 18 | the same in every take |
| Spirit Shield | B, B, B + HK | Polar Blast | starts, does no damage | the same in every take |
| Shadow Shoulder | F, F + LK | Directional Ice | hits, 16 | the same in every take |
| Red Shadow Shoulder | B, B, F + HK | Super Slide | hits, 24 | the same in every take |

<a id="noob-saibot"></a>

### Noob Saibot

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Disabling Cloud | D, F + LP | Ice Blast | hits, 5 | 2 of 3 takes the same. Open: the cloud leaves no second one behind on a guard |
| Shadow Charge | F, F + HP | Ice Clone | hits, 14 | 0 of 3 takes the same. Meant: the damage counts when he is thrown and not when he lands. A guard is hit by the shadow instead of being passed |
| Teleport Slam | D, U + HP | Directional Ice | hits, 16 | 2 of 3 takes the same. Open: one sound too many on a guard |

<a id="rain"></a>

### Rain

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Storm Orb | D, F + HP | Ice Blast | hits, 20 | 2 of 3 takes the same. Meant: flies on straight, where the Trilogy's stops to be steered |
| Lightning | B, B + HP | Polar Blast | hits, 9 | 0 of 3 takes the same. Open: one sound is missing, and after a guard he recovers 15 steps earlier |
| Super Roundhouse | B, F + HK | Ice Shatter | hits, 22 | 2 of 3 takes the same. Meant: the enemy flies out of one side of the screen and comes in at the other in the Trilogy. Here he lands out of sight |

<a id="rayden"></a>

### Rayden

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Lightning | D, F + LP | Ice Blast | hits, 22 | 1 of 3 takes the same. Meant: ends at the edge of this game's screen |
| Reverse Lightning | D, B + LP | Air Ice Blast | hits, 22 | 0 of 3 takes the same. Meant: comes in from the other edge of the screen, and that lies elsewhere than in the Trilogy, so it hits 6 steps later |
| Teleport | D, U | Directional Ice | starts, does no damage | the same in every take |
| Torpedo | B, B, F, also in the air | Ice Clone | hits, 30 | 0 of 3 takes the same. Open: the enemy is carried 33 dots less far, and one shout differs on a guard |
| Shocker | hold and release HP | Ice Shatter | hits, 32 | the same in every take |

<a id="reptile"></a>

### Reptile

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Fast Forceball | F, F + HP+LP | Directional Ice | hits, 18 | 2 of 3 takes the same. Open: the enemy flies 14 dots off |
| Acid Spit | F, F + HP | Ice Blast | hits, 15 | the same in every take |
| Slow Forceball | B, B + HP+LP | Ice Clone | hits, 18 | 0 of 3 takes the same. Open: the enemy flies 31 dots off, and one sound is missing |
| Elbow Dash | B, F + LK | Ice Shatter | hits, 13 | 2 of 3 takes the same. Meant: the enemy lands 28 dots off, because bodies don't push each other here |
| Invisibility | U, D + HK | Freeze on Contact | starts, does no damage | not compared. Was not recorded in the original |

<a id="scorpion"></a>

### Scorpion

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Spear | B, B + LP | Ice Blast | hits, 8 | the same in every take |
| Teleport Punch | D, B + HP | Directional Ice | hits, 15 | the same in every take |
| Air Throw | Block, in the air | Air Ice Blast | hits, 32 | 0 of 1 takes the same. Open: the enemy lands 19 dots off |

<a id="sektor"></a>

### Sektor

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Straight Missile | F, F + LP | Ice Blast | hits, 20 | the same in every take |
| Teleport Uppercut | F, F + LK, also in the air | Directional Ice | hits, 16 | the same in every take |
| Heat-Seeking Missile | F, D, B + HP | Air Ice Blast | hits, 20 | 0 of 3 takes the same. Open: climbs and falls up to 15 dots off its way in the Trilogy |
| Double Missile | B, B, F + LP | Ice Shatter | hits, 40 | 1 of 3 takes the same. Open: the blasts are up to 16 dots off |

<a id="shang-tsung"></a>

### Shang Tsung

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Flaming Skull | B, B + HP | Ice Blast | hits, 13 | the same in every take |
| Two Flaming Skulls | B, B, F + HP | Air Ice Blast | hits, 22 | 0 of 3 takes the same. Meant: skulls after the first one miss an enemy who already flies out of the screen, and burst up to 25 dots off |
| Three Flaming Skulls | B, B, F, F + HP | Ice Clone | hits, 31 | 0 of 3 takes the same. Meant: skulls after the first one miss an enemy who already flies out of the screen, and burst up to 25 dots off |
| Volcanic Eruption | F, B, B + HK | Ice Shatter | hits, 8 | 0 of 3 takes the same. Open: the skulls hit some steps earlier, and fall out of sight sooner |

<a id="sheeva"></a>

### Sheeva

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Fireball | D, F + HP | Ice Blast | hits, 26 | the same in every take |
| Ground Pound | B, D, B + HK | Ice Shatter | hits, 16 | the same in every take |
| Teleport Stomp | D, U | Directional Ice | hits, 32 | 2 of 3 takes the same. Meant: the enemy lands 26 dots off, because bodies don't push each other here |

<a id="sindel"></a>

### Sindel

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Fireball | F, F + LP | Ice Blast | hits, 20 | the same in every take |
| Air Fireball | F, F + LP, in the air | Air Ice Blast | hits, 20 | not compared. Was not recorded in the original |
| Banshee Scream | F, F, F + HP | Ice Shatter | hits, 3 | 0 of 3 takes the same. Open: pictures of the waves differ, and a guard ends one wave early |
| Flight | B, B, F + HK | Directional Ice | starts, does no damage | 0 of 3 takes the same. Open: hovers on one height, where the Trilogy lets her sink and rise by 20 dots, and lasts 6 steps longer |

<a id="smoke"></a>

### Human Smoke

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Spear | B, B + LP | Ice Blast | hits, 8 | the same in every take |
| Teleport Punch | D, B + HP | Directional Ice | hits, 15 | the same in every take |
| Air Throw | Block, in the air | Air Ice Blast | hits, 32 | 0 of 1 takes the same. Open: the enemy lands 19 dots off |

<a id="sonya"></a>

### Sonya

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| Energy Rings | D, F + LP | Ice Blast | hits, 19 | the same in every take |
| Square Wave Punch | F, B + HP | Directional Ice | hits, 27 | 1 of 3 takes the same. Open: 24 dots off its way near the enemy, and she looks the other way after a guard |
| Leg Grab | D, D + LP | Ice Clone | hits, 24 | the same in every take |
| Bicycle Kick | B, B, D + HK | Ice Shatter | hits, 4 | 2 of 3 takes the same. Meant: the enemy flies 27 dots less high, because this game slows him near the player |

<a id="stryker"></a>

### Stryker

| Move | Command | Unlocked by | In the running game | Beside the Trilogy |
|---|---|---|---|---|
| High Grenade | D, B + HP | Air Ice Blast | hits, 21 | the same in every take |
| Low Grenade | D, B + LP | Ice Blast | hits, 21 | the same in every take |
| Riot Gun | B, F + HP | Polar Blast | hits, 35 | the same in every take |
| Baton Trip | F, B + LP | Ice Shatter | hits, 26 | the same in every take |
| Baton Toss | F, F + LK | Directional Ice | hits, 24 | 0 of 3 takes the same. Meant: can't grab somebody at the far end of the screen, whom he runs past here |
