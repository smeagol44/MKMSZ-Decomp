# Several fighters at once

What it takes to have more than one SOUL fighter in the game: as opponents, as Shang Tsung's morphs, and as a second
player, here or over a network. The first stage is built and in the application. The rest is a plan with its evidence.

*Seen* means that it ran in this campaign. *Read* means that the recovered code says so. *Plan* is neither yet.

* [What works now](#what-works-now)
* [What a fighter is made of](#what-a-fighter-is-made-of)
* [Findings, one by one](#findings-one-by-one)
* [Architecture](#architecture)
* [Roadmap](#roadmap)
* [Try it](#try-it)

## What works now

**Temple's Scorpion has a body of his own.** He never had one: the game shows the player's file with other colors.
So whoever played an imported fighter met himself in yellow, in the opening and in the fight. Now the
opponent is the game's own Scorpion again.

**Anybody can stand in for him.** Settings, *Scorpion in Temple*, takes any installed character. Then two imported fighters are in
the game at the same time, each with his own pictures, scripts, colors and ice, 550 to 709 KB for the second one. He fights
as the game's Scorpion does: walks, blocks, punches, kicks, throws, falls, gets frozen, is beaten.

| Check | Result |
|---|---|
| All 28 as the stand-in, each against the next one, 5,000 steps of random fighting | 28 of 28: no error, and neither ever shows somebody else's picture |
| The same fight with Sub-Zero and with Jax against the game's Scorpion | equal positions and health at every step looked at |
| Opening, ice, defeat by a punch and by an uppercut | looked at |
| Every enemy of Wind, Water, Fire and Fortress replaced by the stand-in (an experiment, not in the menus) | they walk, climb, fall and die there. Up to two were alive at once, from one body |

**What he doesn't have** are his special moves, combos and sounds. That is [stage 2](#roadmap).

## What a fighter is made of

| Part | Whose it is | For a second one |
|---|---|---|
| **File**: pictures, scripts, palettes | One for each *kind* of actor. A table by kind gives the address of a word that holds the file's address | Another word and another file. *Seen* |
| **Added part**: more pictures, scripts, moves | The character's own region of memory | Another region. *Seen* |
| **Actor and controller**: place, picture, health, action, script position | Each has his own, from pools. The controller pool links 64 records | Nothing to do. *Seen* |
| **Notes** of moves in progress: what flies, whom he holds, cooldowns | One set at the start of the region (`N_*` in `act.c`) | One set for each. *Plan* |
| **Move runtime** | Asks for *the* player in 35 places | An owner in place of the player. *Plan* |
| **Commands** | Tables of the game, read for the player's pad only | Enemies have none. They need a chooser. *Plan* |
| **Sounds** | Written into the image's sound bank, 28 at most | A share of the places, or a longer bank. *Plan* |
| **Patches** of the game's code: combos, power gates, help, icons, run rate | One player's | Stay his. For a second player some need the owner. *Plan* |

## Findings, one by one

**Actor ownership.** A picture is drawn from the file that the actor itself points to, so nothing in drawing knows a player. An
enemy of kind `0x12` with a file of its own is complete. Both tables that give a file by kind (`0x800A036C`, `0x800B1508`) were
set to the new word. Temple's opening reads the player's file in five places, which now load the other one. *Seen.*

**Animation state.** The position in a script is in the controller, and scripts start at offsets in the file. One thing is shared: five
instructions pick a picture of a fall by its place in the script. Imported falls have other lengths, so for the player
these were patched in the code, for everybody. The second body gets the difference at the same five places,
when the script is his. *Seen.*

**Memory.** The console's 4 MB are full. The guest has 8 MB here. Of the upper half, measured in long random play on all eight stages:

| Range | Use |
|---|---|
| `0x400000` to `0x4F0000` | Free. Now the second body, 960 KB |
| `0x500000` to about `0x5F8000` | Files being loaded, and locals of recovered C beside the thread records. Not free |
| `0x610000` to `0x6C0000` | The player's added part, 704 KB |
| `0x6C0000` to `0x780000` | Nearly free: single words of host stacks at `0x6DFD50` and `0x780000` |

Bodies in full need 550 to 709 KB with their file, so a third fits after sharing less than a megabyte better, and a fourth
doesn't. The way out is the size of `RAM_SIZE`: the guest's addresses leave room for 512 MB, and only the engine's
own table of hooks and snapshots grow with it. *Plan.*

**Processes.** Each move is a process of the game with its own stack, and the program's position is on it. That already
allows several at once. `act_start` has to tell which fighter's program it is, by an address in his region. *Read.*

**Projectiles.** A strike looks for controllers of a class. The player's look for enemies, classes 2 to 5. The game's enemies throw things at
the player with the same functions and another class, so an owner's *side* in the strike is enough. *Read.*

**Collision.** Two traps for more than two opponents: the main loop checks the floor and walls for the player and for
classes 2 and 3 only, and nine other functions look at those two only. Four opponents exist, but a
third and fourth are second-class. Up to three full fighters, with the player, need nothing. *Read.*

**Input.** The scheduler starts actions from masks of one pad, and `g_player_controller` is read in 209 files, 1,039 times. This is the largest
part of a second player. The callback table for a second pad at `0x8009A9D4` is complete, but holds development controls. *Read.*

**Camera.** It follows the player. The game has a second one that frames the player and an opponent, zooms and holds the edges of
the view: `camera_track_opponent`, for its boss fights. It takes any two controllers of the right classes, which is most of what two players in one view need. *Read.*

**Progression.** Experience, items, lives, the retry point and doors belong to one player (`player_experience` has 54 uses). A second one should share them. Falls into the
depths, crushing columns and stage ends test the player only. *Read.*

**Determinism.** Everything about moves is in the guest's memory by design. An experiment shows that this pays:
every seven steps the whole stage was copied, played on for seven steps with other
input, put back, and played with the right input. The 8 MB at the end are equal to those of a run that never went back. That held for six runs of
1,500 to 2,500 steps with imported fighters on six stages, one of them with two of them. *Seen.*

* It needs `BYWARD_THREADS=off`. Otherwise functions that wait are recovered C on host stacks, which a copy doesn't
  hold, and the same check then fails as expected. That setting costs about a sixth of the speed: around 0.9 ms for a step, on this machine.
* Copying takes 10 MB, twice. The seven extra steps and the copies together took under 1 ms for each step played, so a correction by eight steps fits into one frame of 33 ms.
* Between two computers it also needs equal builds and options, and sounds and pictures that wait until a step is certain.

## Architecture

**A fighter is an instance.** `Build` has its region (`at`, `limit`) since this campaign, and `rival_build` makes one that owns nothing but a body. The
next step is to give the same to `Cast` and the notes:

```c
typedef struct {
    Build body;       /* region, file, scripts. As now */
    const Cast *cast; /* his moves, in his region */
    Word notes;       /* what is in progress */
    Word controller;  /* who he is now, or 0 */
    int side;         /* whom he hits */
} Fighter;
```

1. **Find the owner by address.** A process of a move starts at an address in its fighter's region. So `act.c` finds the fighter from the program counter, and no table
   can go out of date. `player(s)` and `player_actor(s)` become `owner(s)`, and `CAST_VA` the region's start.
2. **One region for each, with one layout.** The same code and offsets, another base. Transforming is then a change of the
   file's address and of the base, not a load.
3. **Kinds for bodies.** The game's kind stays the index for enemies. An imported opponent takes the kind whose behavior he
   should have, and gets a word for his file, as the rival does.
4. **What the engine keeps.** `byward/soul` knows packages and nothing of this. `Fighter` is this game's.
5. **Never in host memory.** Whatever changes while playing stays in the guest's memory. This is what makes going back possible.

## Roadmap

| Stage | Contains | Depends on | Size |
|---|---|---|---|
| 1. Independent bodies | Region, file and falls for each | | **Done** |
| 2. Moves with an owner | `Fighter` as above, notes for each, strikes with a side, sounds shared out | 1 | Medium. `act.c`, 35 places, and the replay of all moves as the check |
| 3a. Morphs | Shang Tsung changes his file and base to another installed character for some seconds. Commands stay his | 2 | Small after 2. The other bodies have to be loaded with the stage: one or two at a time |
| 3b. Opponents and bosses | Imported fighters in the Randomizer's enemy plan, with moves chosen by distance and chance as the game's own enemies do. Per package a short list: which move, from how far, how often | 2 | Medium. A body for each kind in a stage. One loose end: in Fortress a beaten stand-in stays on the ground |
| 4. Second player | A second pad's masks, owner for the input scheduler, shared progress, the camera for two, rules for falls and doors | 2 | Large. 209 files know one player. Better a class of its own for player 2 and one function after the other than to change what `g_player_controller` means |
| 5. Over a network | Input exchange, going back as above, sounds and pictures that wait | 4 for two players. The going back is proven for one | Large, but no longer uncertain |

**Recommended next: stage 2.** Everything else needs it, it can be checked completely against today's 117 moves, and it stays inside of `soul/`. After it 3a is a small
step with something to see. I would not begin with stage 4: it touches the most code and shows nothing until most of it is done.

## Try it

```sh
probe MKMSZ.z64 --stage 0 --retry 3 --seed A --character FOLDER/jax --rival FOLDER/scorpion --run 240:0,20:8000,300:0 --shot 300
probe MKMSZ.z64 --stage 3 --seed A --rival FOLDER/reptile --everywhere 1 --run 300:0,60:2000 --shot 350
BYWARD_THREADS=off probe MKMSZ.z64 --stage 0 --seed A --character FOLDER/rayden --run 300:2000 --rewind 7
roster_play.py build/absolute-zero/linux-gcc/probe MKMSZ.z64 FOLDER rivals --steps 5000
```

In the code: `rival_*` in [build.c](../absolute-zero/soul/build.c) and [build.h](../absolute-zero/soul/build.h), its place in
[run.c](../absolute-zero/randomizer/run.c), and the test without media in [character.c](../absolute-zero/tests/character.c).
