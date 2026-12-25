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
| Moves, 4 / 4 / 3 | Defined / seen to start in the running game / seen to damage the first enemy |
| Combos, 3 / 3 | Strings / seen to hit with every press |

**What everybody has:** his own pictures for all states of the game's player, with up to
31 colors; punches, kicks, uppercut, sweep, roundhouse, jump attacks and a throw; his own combos
from the Trilogy; his voices and the sounds of his moves; an icon, a help text and a
command for each move; other colors for the clothes; and the powers of the game that unlock his moves one
by one, in the story and in the Randomizer.

**What nobody has:** fatalities and other finishers, Aggressor, Brutalities, and moves
of the running game. This game has no place for them. Damage follows this game's scale.

## Overview

| Character | Special moves | Loads | Moves | Combos | Notes |
|---|---|---|---:|---:|---|
| [Baraka](#baraka) | Full | yes | 4 / 4 / 4 | 3 / 3 | Blade Spin has a command of its own, since Run is taken. |
| [Classic Sub-Zero](#classic-sub-zero) | Full | yes | 2 / 2 / 0 | 3 / 3 | His slide is the game's own. |
| [Cyber Smoke](#cyber-smoke) | Full | yes | 4 / 4 / 3 | 4 / 4 |  |
| [Cyrax](#cyrax) | Full | yes | 5 / 5 / 3 | 3 / 3 | The teleport and the air throw have commands without Run and directions. |
| [Ermac](#ermac) | Full | yes | 3 / 3 / 3 | 4 / 4 |  |
| [Jade](#jade) | Full | yes | 6 / 6 / 5 | 3 / 3 |  |
| [Jax](#jax) | Full | yes | 6 / 6 / 6 | 3 / 3 | Ground Pound has a command in place of a held button. |
| [Johnny Cage](#johnny-cage) | Full | yes | 5 / 5 / 5 | 2 / 2 |  |
| [Kabal](#kabal) | Full | yes | 4 / 4 / 4 | 8 / 8 | Ground Saw has a command without Run. The dash leaves the enemy spinning. |
| [Kano](#kano) | Full | yes | 6 / 6 / 6 | 6 / 6 | Both Cannonballs have commands in place of held buttons. |
| [Khameleon](#khameleon) | Full | yes | 5 / 5 / 4 | 2 / 2 | Has moves of Kitana and Mileena at the same time. In the Trilogy she changes between them. Her grey clothes stay grey with every outfit. |
| [Kitana](#kitana) | Full | yes | 4 / 4 / 3 | 2 / 2 |  |
| [Kung Lao](#kung-lao) | Full | yes | 4 / 4 / 3 | 3 / 3 | The spin has a command in place of repeated Run. |
| [Liu Kang](#liu-kang) | Full | yes | 5 / 5 / 5 | 4 / 4 | Bicycle Kick has a command in place of a held button. |
| [Mileena](#mileena) | Full | yes | 3 / 3 / 3 | 5 / 5 |  |
| [Nightwolf](#nightwolf) | Full | yes | 5 / 5 / 4 | 3 / 3 | Spirit Shield keeps everything off him. It doesn't send projectiles back. |
| [Noob Saibot](#noob-saibot) | Full | yes | 3 / 3 / 3 | 2 / 2 | The cloud holds an enemy. Disabled buttons would mean nothing to this game's enemies. He stays black with every outfit. |
| [Rain](#rain) | Full | yes | 3 / 3 / 3 | 3 / 3 | The orb carries an enemy up and drops him. It isn't steered. |
| [Rayden](#rayden) | Full | yes | 5 / 5 / 4 | 3 / 3 |  |
| [Reptile](#reptile) | Full | yes | 5 / 5 / 4 | 3 / 3 |  |
| [Scorpion](#scorpion) | Full | yes | 3 / 3 / 3 | 3 / 3 |  |
| [Sektor](#sektor) | Full | yes | 4 / 4 / 4 | 4 / 4 |  |
| [Shang Tsung](#shang-tsung) | Partial | yes | 4 / 4 / 4 | 3 / 3 | Missing: morphs into others. One character is loaded at a time. The eruption comes out where the enemy stands. |
| [Sheeva](#sheeva) | Full | yes | 3 / 3 / 3 | 5 / 5 |  |
| [Sindel](#sindel) | Full | yes | 4 / 4 / 3 | 5 / 5 | Flight ends by itself or with a second press. |
| [Human Smoke](#smoke) | Full | yes | 3 / 3 / 3 | 5 / 5 | His clothes are grey, so the outfit setting doesn't show. |
| [Sonya](#sonya) | Full | yes | 4 / 4 / 4 | 7 / 7 | Leg Grab throws the enemy without the pair of them drawn together. |
| [Stryker](#stryker) | Full | yes | 5 / 5 / 5 | 4 / 4 | Baton Toss throws the enemy without the pair of them drawn together. |

28 characters, 117 special moves, 27 characters full.

**Not in:** Motaro and Shao Kahn. Their pictures are packed in another way than those of the
fighters, and neither has the poses that a player of this game needs, such as ducking
or being thrown. The two hidden entries 28 and 29 of the Trilogy's list repeat others.

**Checked for each of them** in the running game: every state, every normal attack, the throw,
falls and death by eye, every special move with an enemy, every combo until its last
hit, and eight stages with random input. The [report](campaigns/soul/soul2.md) has the
numbers, and the records are [moves.tsv](campaigns/soul/soul2/moves.tsv) and [combos.tsv](campaigns/soul/soul2/combos.tsv). Nobody has played whole campaigns with all of them yet, and balance is a first guess.

## Moves

F, B, U and D are forward, back, up and down, one after the other. HP, LP, HK and LK are the punches and kicks.
The last column has the health that the first enemy of Temple lost. Moves without damage are ice, nets, teleports, shields, invisibility, flight and lifts.

<a id="baraka"></a>

### Baraka

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Blade Spark | D, B + HP | Ice Blast | hits, 24 |
| Blade Fury | B, B, B + LP | Ice Shatter | hits, 40 |
| Blade Spin | F, D, F + HK | Polar Blast | hits, 16 |
| Blade Swipe | B, B + HP | Directional Ice | hits, 22 |

<a id="classic-sub-zero"></a>

### Classic Sub-Zero

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Ice Blast | D, F + LP | Ice Blast | starts, does no damage |
| Ground Ice | D, B + LK | Directional Ice | starts, does no damage |

<a id="cyber-smoke"></a>

### Cyber Smoke

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Spear | B, B + LP | Ice Blast | hits, 8 |
| Teleport Uppercut | F, F + LK, also in the air | Directional Ice | hits, 16 |
| Invisibility | U, U + Run while Block is held | Air Ice Blast | starts, does no damage |
| Air Throw | Block, in the air | Ice Clone | hits, 32 |

<a id="cyrax"></a>

### Cyrax

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Energy Net | B, B + LK | Ice Blast | starts, does no damage |
| Bomb | F, F + HK | Ice Clone | hits, 18 |
| Far Bomb | B, B, F + HK | Ice Shatter | hits, 18 |
| Implosion Teleport | F, D + LP | Directional Ice | starts, does no damage |
| Air Throw | Block, in the air | Air Ice Blast | hits, 32 |

<a id="ermac"></a>

### Ermac

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Fireball | D, B + LP | Ice Blast | hits, 20 |
| Teleport Punch | D, B + HP | Directional Ice | hits, 15 |
| Telekinetic Slam | B, D, B + HK | Ice Shatter | hits, 9 |

<a id="jade"></a>

### Jade

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Razor-Rang | B, F + LP | Ice Blast | hits, 20 |
| High Razor-Rang | B, F + HP | Air Ice Blast | hits, 20 |
| Low Razor-Rang | B, F + LK | Ice Clone | hits, 20 |
| Returning Razor-Rang | B, B, F + LP | Ice Shatter | hits, 20 |
| Shadow Kick | D, F + LK | Directional Ice | hits, 19 |
| Shadow Glow | B, F + HK | Polar Blast | starts, does no damage |

<a id="jax"></a>

### Jax

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Missile | B, F + HP | Ice Blast | hits, 16 |
| Double Missile | F, F, B, B + HP | Air Ice Blast | hits, 32 |
| Gotcha Grab | F, F + LP | Ice Clone | hits, 4 |
| Dash Punch | F, F + HK | Directional Ice | hits, 20 |
| Ground Pound | D, D + LK | Ice Shatter | hits, 16 |
| Backbreaker | Block, in the air | Super Slide | hits, 32 |

<a id="johnny-cage"></a>

### Johnny Cage

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| High Shadow Bolt | F, D, B + HP | Ice Blast | hits, 21 |
| Low Shadow Bolt | B, D, F + LP | Air Ice Blast | hits, 21 |
| Shadow Uppercut | B, D, B + HP | Ice Shatter | hits, 29 |
| Shadow Kick | B, F + LK | Directional Ice | hits, 16 |
| Red Shadow Kick | B, B, F + HK | Super Slide | hits, 24 |

<a id="kabal"></a>

### Kabal

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Plasma Burst | B, B + HP | Ice Blast | hits, 23 |
| Air Plasma Burst | B, B + HP, in the air | Air Ice Blast | hits, 23 |
| Nomad Dash | B, F + LK | Directional Ice | hits, 2 |
| Ground Saw | B, B, B + HK | Ice Clone | hits, 18 |

<a id="kano"></a>

### Kano

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Knife Throw | D, B + HP | Ice Blast | hits, 19 |
| Blade Swipe | D, F + HP | Ice Shatter | hits, 26 |
| Choke | D, F + LP | Ice Clone | hits, 8 |
| Cannonball | F, D, F + HK | Super Slide | hits, 24 |
| Rising Cannonball | F, D, F + LK | Directional Ice | hits, 24 |
| Air Throw | Block, in the air | Air Ice Blast | hits, 32 |

<a id="khameleon"></a>

### Khameleon

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Fan Throw | F, F + HP+LP | Ice Blast | hits, 22 |
| Sai Blast | hold and release HP | Ice Blast | hits, 24 |
| Teleport Kick | F, F + LK | Directional Ice | hits, 16 |
| Ball Roll | B, B, D + HK | Super Slide | hits, 16 |
| Fan Lift | B, B, B + HP | Ice Shatter | starts, does no damage |

<a id="kitana"></a>

### Kitana

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Fan Throw | F, F + HP+LP | Ice Blast | hits, 22 |
| Air Fan | F, F + HP, in the air | Air Ice Blast | hits, 22 |
| Fan Lift | B, B, B + HP | Ice Shatter | starts, does no damage |
| Square Wave Punch | D, B + HP | Directional Ice | hits, 27 |

<a id="kung-lao"></a>

### Kung Lao

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Hat Throw | B, F + LP | Ice Blast | hits, 20 |
| Dive Kick | D + HK, in the air | Super Slide | hits, 15 |
| Teleport | D, U | Directional Ice | starts, does no damage |
| Whirlwind Spin | F, D, F + HP | Ice Shatter | hits, 22 |

<a id="liu-kang"></a>

### Liu Kang

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| High Fireball | F, F + HP | Ice Blast | hits, 22 |
| Low Fireball | F, F + LP | Ice Clone | hits, 22 |
| Air Fireball | F, F + HP, in the air | Air Ice Blast | hits, 22 |
| Flying Kick | F, F + HK | Directional Ice | hits, 23 |
| Bicycle Kick | B, F + LK | Super Slide | hits, 27 |

<a id="mileena"></a>

### Mileena

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Sai Blast | hold and release HP | Ice Blast | hits, 24 |
| Teleport Kick | F, F + LK | Directional Ice | hits, 16 |
| Ball Roll | B, B, D + HK | Super Slide | hits, 16 |

<a id="nightwolf"></a>

### Nightwolf

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Arrow | D, B + LP | Ice Blast | hits, 16 |
| Hatchet Uppercut | D, F + HP | Ice Shatter | hits, 18 |
| Spirit Shield | B, B, B + HK | Polar Blast | starts, does no damage |
| Shadow Shoulder | F, F + LK | Directional Ice | hits, 16 |
| Red Shadow Shoulder | B, B, F + HK | Super Slide | hits, 24 |

<a id="noob-saibot"></a>

### Noob Saibot

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Disabling Cloud | D, F + LP | Ice Blast | hits, 5 |
| Shadow Charge | F, F + HP | Ice Clone | hits, 14 |
| Teleport Slam | D, U + HP | Directional Ice | hits, 16 |

<a id="rain"></a>

### Rain

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Storm Orb | D, F + HP | Ice Blast | hits, 20 |
| Lightning | B, B + HP | Polar Blast | hits, 9 |
| Super Roundhouse | B, F + HK | Ice Shatter | hits, 22 |

<a id="rayden"></a>

### Rayden

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Lightning | D, F + LP | Ice Blast | hits, 22 |
| Reverse Lightning | D, B + LP | Air Ice Blast | hits, 22 |
| Teleport | D, U | Directional Ice | starts, does no damage |
| Torpedo | B, B, F, also in the air | Ice Clone | hits, 30 |
| Shocker | hold and release HP | Ice Shatter | hits, 32 |

<a id="reptile"></a>

### Reptile

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Fast Forceball | F, F + HP+LP | Directional Ice | hits, 18 |
| Acid Spit | F, F + HP | Ice Blast | hits, 15 |
| Slow Forceball | B, B + HP+LP | Ice Clone | hits, 18 |
| Elbow Dash | B, F + LK | Ice Shatter | hits, 13 |
| Invisibility | U, D + HK | Freeze on Contact | starts, does no damage |

<a id="scorpion"></a>

### Scorpion

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Spear | B, B + LP | Ice Blast | hits, 8 |
| Teleport Punch | D, B + HP | Directional Ice | hits, 15 |
| Air Throw | Block, in the air | Air Ice Blast | hits, 32 |

<a id="sektor"></a>

### Sektor

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Straight Missile | F, F + LP | Ice Blast | hits, 20 |
| Teleport Uppercut | F, F + LK, also in the air | Directional Ice | hits, 16 |
| Heat-Seeking Missile | F, D, B + HP | Air Ice Blast | hits, 20 |
| Double Missile | B, B, F + LP | Ice Shatter | hits, 40 |

<a id="shang-tsung"></a>

### Shang Tsung

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Flaming Skull | B, B + HP | Ice Blast | hits, 13 |
| Two Flaming Skulls | B, B, F + HP | Air Ice Blast | hits, 22 |
| Three Flaming Skulls | B, B, F, F + HP | Ice Clone | hits, 31 |
| Volcanic Eruption | F, B, B + HK | Ice Shatter | hits, 8 |

<a id="sheeva"></a>

### Sheeva

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Fireball | D, F + HP | Ice Blast | hits, 26 |
| Ground Pound | B, D, B + HK | Ice Shatter | hits, 16 |
| Teleport Stomp | D, U | Directional Ice | hits, 32 |

<a id="sindel"></a>

### Sindel

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Fireball | F, F + LP | Ice Blast | hits, 20 |
| Air Fireball | F, F + LP, in the air | Air Ice Blast | hits, 20 |
| Banshee Scream | F, F, F + HP | Ice Shatter | hits, 3 |
| Flight | B, B, F + HK | Directional Ice | starts, does no damage |

<a id="smoke"></a>

### Human Smoke

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Spear | B, B + LP | Ice Blast | hits, 8 |
| Teleport Punch | D, B + HP | Directional Ice | hits, 15 |
| Air Throw | Block, in the air | Air Ice Blast | hits, 32 |

<a id="sonya"></a>

### Sonya

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| Energy Rings | D, F + LP | Ice Blast | hits, 19 |
| Square Wave Punch | F, B + HP | Directional Ice | hits, 27 |
| Leg Grab | D, D + LP | Ice Clone | hits, 24 |
| Bicycle Kick | B, B, D + HK | Ice Shatter | hits, 4 |

<a id="stryker"></a>

### Stryker

| Move | Command | Unlocked by | In the running game |
|---|---|---|---|
| High Grenade | D, B + HP | Air Ice Blast | hits, 21 |
| Low Grenade | D, B + LP | Ice Blast | hits, 21 |
| Riot Gun | B, F + HP | Polar Blast | hits, 35 |
| Baton Trip | F, B + LP | Ice Shatter | hits, 26 |
| Baton Toss | F, F + LK | Directional Ice | hits, 24 |
