# Several fighters at once

What it takes to have more than one SOUL fighter in the game: as opponents, as Shang Tsung's morphs, and as a second
player, here or over a network. The current implementation is summarized first.
The original investigation and roadmap below describe the earlier prototype.

*Seen* means that it ran in this campaign. *Read* means that the recovered code says so. *Plan* is neither yet.

* [Gemini II](#gemini-ii)
* [Gemini I](#gemini-i)
* [First SOUL prototype](#first-soul-prototype)
* [What a fighter is made of](#what-a-fighter-is-made-of)
* [Findings, one by one](#findings-one-by-one)
* [Architecture](#architecture)
* [Roadmap](#roadmap)
* [Try it](#try-it)

## Gemini II

[Local Training and Versus](campaigns/gemini/gemini2.md) let a second
human take the opposing role. In these rooms both fighters use the
player process. The second receives its own action map, direction history,
body-specific walk steps and power callbacks. The service routes original
reads of player state at identified instruction sites. It leaves the
campaign's player globals intact. A fighter's controller owns the action
in progress. A paired reaction can still use its attacker's resources.

A fighter change rebuilds the pair. A round restart rebuilds the private
stage from that loadout. The match carries only the survivor state that
the active rules allow. Local input, replay masks, camera tracking and
the two hit indicators are indexed by player. Class searches for a foe,
throws and projectile victims still assume opposing roles. Gemini III
needs friendly actors and independently chosen enemy targets before it
can use this path in Temple.

## Gemini I

[Training](../absolute-zero/RUN.md#training) and new games with an imported
Temple rival use the two-fighter dispatcher. The same installed character
can fill both positions. Both can run their own attacks, combo trees and
specials. The earlier visual replacement path remains for older replays.
The broad enemy substitution experiment below still tests bodies only.

* **Immutable resources** come from the loadout. The stage owns the writable
  regions and [two live bindings](../absolute-zero/soul/fighters.c). A
  child records its owner's generation. Controller recycling removes its
  previous binding. A stale generation stops the child on dispatch.
* **Runtime state** includes separate action notes, inputs, meters, normal
  strike records where they could alias and choices for the opponent. The
  second sound set extends the session bank. Each side has its own shot class.
* **Scope in Gemini I** was one player and one opponent. A private scripted
  pad exercised the second input path. The public game used a decision
  policy for that position. Those policies remain available in Training.

See [the capability table and handoff](campaigns/gemini/gemini1.md) for
the tested range, adaptations and reproduction steps.

## First SOUL prototype

[Prometheus IV](campaigns/prometheus/prometheus4.md) supersedes the memory
budget and rollback proposal below. Its tests load 32 independent bodies
in a single layout and play a pair larger than both former windows. The
game still binds only the player and the Temple rival. The observations
and play counts in this section are from the original SOUL work.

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

This prototype lacked his special moves, combos and sounds. See the original [roadmap](#roadmap) and the [current implementation](#gemini-i).

## What a fighter is made of

| Part | Whose it is | For a second one |
|---|---|---|
| **File**: pictures, scripts, palettes | One for each *kind* of actor. A table by kind gives the address of a word that holds the file's address | Another word and another file. *Seen* |
| **Added part**: more pictures, scripts, moves | The character's own region of memory | Another region. *Seen* |
| **Actor and controller**: place, picture, health, action, script position | Each has his own, from pools. The original lists contain 80 actors and 65 controllers | Bounded overflow for imported-player requests. Target selection is separate |
| **Notes** of moves in progress: what flies, whom he holds, cooldowns | One native `ActNotes` in the stage | One set for each owner. *Plan* |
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

**Historical memory survey.** The original console used 4 MiB. The earlier
PC design put both characters inside an 8 MiB core. Long random play on
all eight stages gave these observations for the upper half.

| Range | Use |
|---|---|
| `0x400000` to `0x4F0000` | Former second body, 960 KiB |
| `0x500000` to about `0x5F8000` | Files being loaded, and locals of recovered C beside the thread records. Not free |
| `0x610000` to `0x6C0000` | Former player window, 704 KiB. Only shared dispatch code stays here |
| `0x6C0000` to `0x780000` | Nearly free: single words of host stacks at `0x6DFD50` and `0x780000` |

The current builder places each body outside the core in its own
allocation. The loadout owns the templates and the stage owns the writable
copies. This leaves the hook table and the core size unchanged.

**Processes.** Each move is a process of the game with its own stack, and the program's position is on it. That already
allows several at once. The current `act_start` selects a program and index. Its PC is shared. Owner identity still needs to follow the process.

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

**Determinism in the original experiment.** Moves were then entirely in guest memory. In that test,
every seven steps the whole stage was copied, played on for seven steps with other
input, put back, and played with the right input. The 8 MB at the end are equal to those of a run that never went back. That held for six runs of
1,500 to 2,500 steps with imported fighters on six stages, one of them with two of them. *Seen.*

* It needs `BYWARD_THREADS=off`. Otherwise functions that wait are recovered C on host stacks, which a copy doesn't
  hold, and the same check then fails as expected. That setting costs about a sixth of the speed: around 0.9 ms for a step, on this machine.
* Copying takes 10 MB, twice. The seven extra steps and the copies together took under 1 ms for each step played, so a correction by eight steps fits into one frame of 33 ms.
* Between two computers it also needs equal builds and options, and sounds and pictures that wait until a step is certain.

The current [rewind check](../absolute-zero/README.md#memory-and-allocation-checks)
also copies live regions and native stage state. A suspended native fiber
still requires input reconstruction.

## Architecture

**A fighter is an instance.** `Build` owns a template through its loadout
and `rival_build` can create a separate body without binding any game
tables. The following is a design sketch for Gemini.

```c
typedef struct {
    Build body;       /* region, file, scripts. As now */
    const Cast *cast; /* immutable moves, runtime binding only */
    ActNotes notes;   /* native values for this owner */
    Word controller;  /* who he is now, or 0 */
    int side;         /* whom he hits */
} Fighter;
```

1. **Resolve the live owner.** Bind a move process to its fighter and distinguish recycled records. Carry the binding into effects, hits and throws. Check exit, cancellation and replacement.
2. **Keep bodies independent.** Share a template where appropriate. The mutable file, offsets and texture words must resolve in the right stage and for the right instance.
3. **Kinds for bodies.** The game's kind stays the index for enemies. An imported opponent takes the kind whose behavior he
   should have, and gets a word for his file, as the rival does.
4. **What the engine keeps.** `byward/soul` knows packages and nothing of this. `Fighter` is this game's.
5. **Capture reversible state.** Keep mutable native fields in the stage snapshot. Reconstruct runtime bindings from stable identities. Never serialize host pointers.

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
