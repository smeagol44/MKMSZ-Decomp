# Poses that a fighter never had

This game has ropes, ledges and posts to balance on. The Trilogy has none, so its fighters have no
pictures for them. `soul/poses.c` makes such pictures out of others of the same fighter while he is
imported. The results are ordinary sprites: PNG files in his package, with their origins, for
`animations.json` to show and for anybody to repaint. Nothing asks for the donor's image again.

The procedure is the owner's research from the MKMSZ-Randomizer project. It is preserved in
[research/rope-ledge](research/rope-ledge/handbook.md) with its scripts: 24 rounds, what was turned down
and why. It ended with pictures laid over screenshots and had never been played. This page
says what the importer does with it, and what play changed.

* [In a package](#in-a-package)
* [Climbing](#climbing)
* [Hanging](#hanging)
* [Where they go in the game](#where-they-go-in-the-game)
* [What play showed](#what-play-showed)
* [Another pose, another donor](#another-pose-another-donor)

## In a package

`poses.json` says which poses to make. `soul import` and the application do it for the Trilogy's fighters.
For a package of your own, `soul poses FOLDER` does the same.

```json
{
  "rope-climb": {"make": "climb", "run": "run", "legs": "side-1", "reaches": [[8, 7, 6], [3, 2, 1]], "lean": 25, "nearer": 5},
  "ledge-hang": {"make": "hang", "body": "side-1", "arm": "low-punch-2"}
}
```

The key is the name of the new sprites: `rope-climb-1` to `-6` and `ledge-hang-1` to `-3`. They replace older
ones of that name. `animations.json` has to show them.

| `make` | Key | Meaning |
|---|---|---|
| `climb` | `run` | An animation in which he runs to the right. Usually `run` |
| | `legs` | A sprite that stands sideways with the arms down. Usually `side-1` |
| | `reaches` | For each arm three pictures of the run, counted from 1, the highest fist first. Without it a rule picks them |
| | `lean` | How far he leans back, in degrees, at most 90. Without it the line of his fists decides, up to 30 |
| | `nearer` | How many dots nearer to the rope the second arm's highest picture is, at most 40. Usually 4 |
| | `head` | A sprite whose head he gets, if he runs with his face in the dark |
| `hang` | `body` | A sprite that stands sideways |
| | `arm` | A sprite with an arm straight ahead. Without it the widest one of `low-punch` |

A look at the tools: `byward/cutout.h` cuts, turns and joins pictures of a few colors. It knows no
game and never makes a color that wasn't there. [cutout.c](../byward/tests/cutout.c) and `character_test`
check it and both makers without any media, on the drawn example character.

## Climbing

Somebody who runs has one arm high ahead of him and moves it down to the hip. Turned upright beside a rope, that is
climbing hand over hand.

1. **Pick.** Six pictures of the run, three for each arm, from the highest fist to the lowest. The rule looks for
   the two arcs between the pictures in which the front fist is at the hip, and takes the first picture in each arc
   that gets to three quarters of its height, and the two before it. The owner picked them for Kano,
   Rayden and the ninjas. The rule finds the same ones for the first two, and for one arm of the ninjas.
2. **Cut** at the waist, 45% down, with both arms. The edge is uneven, in a pattern of 4 by 4 dots, so that no line shows.
3. **Legs** of the sprite that stands sideways, with the feet turned to hang. His arms hide the thighs there,
   so those are filled up from below within the outline that he had.
4. **Lean.** A line through each arm's three fists gives an angle. He is turned by their mean, always backwards. The head goes up by 15 degrees.
5. **Distance.** His chest has to stay about equally far from the rope. Where it doesn't, only the rows of the forearm get
   longer or shorter.
6. **Origin.** The fist across, and the feet 12 dots lower than standing, as in the game's own pictures.

Turning works on a picture eight times as large with the Scale2x rule in between (known as RotSprite), so edges are neither
rough nor blurred. The standing rules of the owner: only pictures that he has, no arm added, fists
on the rope, legs not turned.

## Hanging

The sprite that stands sideways, with the arm of a punch turned up by 70 degrees behind the shoulder, the head turned up by 30 and the feet hanging. Two more
pictures swing by 3 degrees around the hand. The origin is the top of the hand, 6 dots to the side and 5 down.

## Where they go in the game

The game's own scripts for ropes and ledges stay, because what they do between the pictures (timing, the second
actor, the way back) belongs to the stage and not to the fighter. Only the pictures in them change. The table is `placed` in
[build.c](../absolute-zero/soul/build.c). Addresses are places in file `0x87`.

| Animation | What the player does | Places |
|---|---|---|
| `rope-climb` | climbs, up or down | `0x334` to `0x388`, 8 |
| `rope-turn` | holds still or changes sides | `0x39c` to `0x3b4`, 3 |
| `rope-catch` | catches it in a jump | `0x320`, `0x324` |
| `rope-hit` | is hit on it | `0x84c` to `0x854`, 3 |
| `ledge-grab` | catches a ledge | `0x290` to `0x2ac`, 8 |
| `ledge-hang` | hangs there | `0x2b4` to `0x2c8`, 6 |
| `balance` | stands on a post | `0xf30` to `0xf4c`, 5 |
| `cast` | calls Polar Blast and other powers | `0xda0` to `0xe48`, 13 |

An animation with another number of pictures is spread over the places. `rope-catch` and `rope-hit` are missing in the imported
fighters and take the climb and the usual hit. `balance` is the Trilogy's dizzy stance, `cast` its victory
pose. A character without any of them jumps or throws there.

**The second part.** On a rope every picture of the game has two parts: Sub-Zero, and his leg behind the rope as a second actor
with its own small place in the texture memory. A whole body in it overwrites other textures. This is what
broke the screen in SOUL II. That part gets an empty picture of 8 by 8 dots, as the Randomizer did.

**Everything else** in those scripts that still showed Sub-Zero now shows him: each picture of the game's own fighter that is known to be a
hit, a fall or another state maps to his picture for it, and the rest to his stance. Only
blood and other effects stay.

## What play showed

The research was right in its anchors and its choice of pictures. All of this was seen in the game: Temple's rope, the ledges in
Wind, Temple's post.

| Expected | In play |
|---|---|
| Hands might miss the rope, or he might jump when he catches it | They hold it. All 28 catch it, climb up and down and let go at the same steps as Sub-Zero (within 10) and at the same places (within 6 dots) |
| The hand on the ledge was a guess | It lies on the edge for fighters with the game's own height above the ground. The others were too low or too high by their difference in [`ground`](soul.md#characterjson), up to 13 dots, so the origin takes that off |
| The rhythm of eight places for six pictures | Kept: each arm holds its pull for two places |
| Robots, Sheeva | Look as in the research: busy, but whole |

The importer's pictures were compared with those of the research's script for all 28 fighters. 252 of 252 are equal dot by dot. One
origin (Cyrax, one rope picture) is one dot off, from rounding a half.

`roster_play.py PROBE MKMSZ.z64 PACKAGES places` repeats the check in play: a pickup, the rope, a ledge and the post, for
everybody, against what Sub-Zero does with the same input. It fails if he does something else, does it elsewhere, or shows anybody but himself.

## Another pose, another donor

* **Another fighter** with a run, a sideways stance and a punch needs six words in `poses.json`. Look at the result: the rule can't tell one arm from the
  other, and that is where it goes wrong.
* **Another pose** is a function beside `climb` and `hang` in `poses.c`, made of the same parts: `sprite`, `runner` (upper body, fist, waist,
  chest), `legs_of`, `dangling`, `change_head`, and the turning in `byward/cutout.h`. Give it a name in `makers`.
* **By hand** always works. Delete the entry in `poses.json` and paint `rope-climb-1.png`.
