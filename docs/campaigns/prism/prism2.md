# Prism II · Time and motion

**Both games fit one simulation step per two video retraces, about 30 steps
per second. A display can run at 60, 120 or 144 frames per
second without changing any outcome, if it only draws between finished
steps.** Stock code from both executables agrees on what a step does: how far
an actor moves, how waits are counted, how a jump is shaped, what input and
camera do. When a console falls behind, movement and waits do not slow by the
same amount, so slowdown changes gameplay and not only speed.

The campaign also found one real content difference that matters for the
Randomizer: **the PS1 Wind stage has one enemy that the N64 lacks**. And it
decoded the PS1 texture, palette and mesh formats, which Prism I listed as
the first blocker for a PS1-style presentation.

This was research only. No N64 source, build input or match status changed.
There is no port, no aggregate PS1 percentage, and no claim that the two
games play identically on real consoles.

| Label | Meaning here |
|---|---|
| **Static** | Comparison of digest-checked images |
| **Bounded** | Stock instructions run in Unicorn on synthetic memory |
| **Emulator** | The whole N64 game in mupen64plus, headless, with no drawing time and no calibrated CPU cost |
| **Synthetic** | Original fixtures with no game data |
| **External** | A claim by the Wiki that was not rechecked |
| **Hypothesis** | Not verified |

There is no PS1 emulator evidence and no console evidence.

## Reproduce

```sh
python3 tools/prism_motion.py      --rom "$ROM" --ps1 "$PS1"  # ~17 s, bounded
python3 tools/prism_engine.py      --rom "$ROM" --ps1 "$PS1"  # ~1 s, tables and bounded
python3 tools/prism_world.py       --rom "$ROM" --ps1 "$PS1"  # ~2 s, static
python3 tools/prism_textures.py    --rom "$ROM" --ps1 "$PS1"  # ~2 s, static
python3 tools/prism_interpolate.py                            # ~1 s, synthetic
PYTHONPATH=tools python3 -m unittest tests.test_prism2        # media-free
lua5.4 tests/bizhawk/cadence_test.lua                         # media-free
```

The tools print counts, record numbers and measurements, never media.
[Pairs used](../../../ps1/prism2/correspondences.tsv) are listed with their scope,
method and limits.

## 1. Timing and scheduling contracts

### What advances with what

| Quantity | Advances per | Evidence |
|---|---|---|
| Game clock, button edges, demo tape, random word's pad mix | video retrace | Bounded, both |
| Actor position | drawn pass: `(v >> 7) + (v >> 8)`, 3/256 of velocity | Bounded, both, 400 cases |
| Gravity, jump shape | dispatch | Bounded, both |
| Contact requests and most hit loops | dispatch, against the simulated pose | Static, N64 |
| Rate animation, camera pan and fade, scenery animation | dispatch | Bounded (camera), Static (scenery) |
| `wait(n)` and animation phases | `extra + 1` ticks per dispatch | Bounded, both (Prism I) |
| Enemy spawn delay | pass of the enemy stream | Static, N64 |

*extra* counts retraces since the last dispatch. The frame loop waits until
it reaches 2, so the normal charge is 3 ticks per dispatch.

### Movement and waits disagree when the game slows

A test actor moves at a fixed velocity while one controller waits. Both
executables give the same distances:

| Wait | 2 retraces per dispatch | 3 | 4 | 6 |
|---|---:|---:|---:|---:|
| 3 | 9 px | 9 | 9 | 9 |
| 12 | 36 px | 27 | 27 | 18 |
| 60 | 180 px | 135 | 108 | 81 |

The test jump takes 51 dispatches and reaches the same height at every
cadence. Its
duration in seconds grows with slowdown, while a wait running beside it
mostly keeps its length. A move that depends on both changes its reach.

### A steady 30 Hz step is what the data was written for

* Combo windows subtract a literal 3 for each `wait(1)`, on both platforms.
  All 31 combo records use windows of 9 or 12, whole multiples of 3.
* Of 860 N64 wait sites, 486 are constants of 3 or less, so they last one
  dispatch at any drawn cadence. Another 329 are longer and scale. 45 take a
  computed value. PS1 has 837 sites in the same proportions (465, 333, 39).

**Answer to the priority question.** A stable step of two retraces keeps
waits, movement, jumps and combo windows in the relation the data assumes,
with the same arithmetic on both platforms. That makes it the best-supported
native cadence. It does not reproduce a console's slowdown, and what the
consoles really do is still unmeasured (§7).

### The platforms differ when they are late

With a synthetic clock, if a loop's CPU work takes 2.3 retraces, the N64
averages 2.3 per dispatch by mixing 2 and 3. The PS1 rounds up to 3 every
time, because it waits for the next retrace. At or below 2 both are equal
(**Bounded**, six loads). So the same small overrun costs more on PS1.

Other checked details:

* A loop with drawing off still dispatches and applies gravity but does not
  move actors, on both. It runs as fast as the CPU allows.
* Retraces that arrive during a dispatch are charged only to controllers
  that come later in the list. Both platforms agree.
* The game clock stops in restricted modes on both. The N64 callback also
  tests for state 0x16, the inventory. The PS1 callback has no such test, and
  which mode its inventory runs in was not checked.
* N64 samples the pad once per loop. PS1 samples it every retrace.

### N64 emulator runs

The owner allowed headless emulator runs for this campaign's cadence
measurements only. The emulator charges a fixed number of cycles per
instruction, so three settings show what CPU cost does. **None of them is the
console.**

| Retraces per dispatch | Cost 1 | Cost 2 | Cost 3 |
|---|---|---|---|
| Bridge demo | 2 always (537) | 2: 509, 3: 14 | 2: 214, 3: 175, 4: 27 |
| Wind demo | 2 always (541) | 2: 288, 3: 157, 4: 3 | 2: 34, 3: 208, 4: 92 |
| Temple, scripted | 2 always (2,068) | 2 always (2,028) | 2: 1,805, 3: 120 |

Dispatches are inferred from resets of the retrace counter on drawn lines. The
log does not watch the dispatcher itself, and a stalled or undrawn stretch
cannot be counted this way. One-time loading gaps are left out.

**A higher CPU cost changed the outcome.** The demo tape holds one pad word
per retrace. With identical input the Bridge demo ends with the player at
x = 4,719, 4,695 or 2,215, and at the highest cost the player dies. The Wind
demo ends at 938, 1,147 or −539. A control at cost 1 played the Bridge demo
twice with different random words and got the same positions and actions for
all 1,021 samples, so chance does not explain it there. At cost 2 two such
passes differed from sample 37 on and ended at the same place. Load times
also move with cost, so this compares whole runs and does not isolate
slowdown.

In the Wind demo at cost 1, 485 of 487 steady moves follow the 3/256 rule
exactly. In Bridge, 109 of 471 do not, because something also moves the
player directly during fights. We did not attribute those moves.

## 2. Animation and presentation

### What may vary and what must not

| Property | Tied to gameplay? | Why |
|---|---|---|
| Which pose is current | **Yes** | The pose selects the bounds used for contact ([Omega V](../omega/05/omega5.md)) |
| Animation events: sound, spawn, strike | **Yes** | They run in the script on the simulated step |
| Scenery animation step | **Yes** | Bridge hazards hurt only during steps 35–37 ([source](../../../src/n64/overlays/bridge/bridge_frame_hazards.c)). Other scripts also read the step |
| Position used for contact | **Yes** | Contact runs once per step: strikes from controllers, stage contacts from the frame loop. The direct strike requests found on N64 are all in controller code |
| Position, camera and scenery transform *as drawn* | No | The draw code only reads them, except the integration step itself |
| Images, palettes, textures, face counts | No | Different per platform behind the same scripts |
| Projection rounding, reciprocal precision | No | Seen in drawing only |

The integration step is the trap. In the original, **drawing is what moves
actors**. A native engine has to split that function: move once per
simulation step, draw as often as it likes.

### PS1 formats decoded

TXD and TSQ were `unknown` in MythologyKombat, and all of these were open in
Prism I.

* **TXD** holds a stage's textures and palettes. All 14 files read to their
  last byte: 3,311 textures (3,116 eight-bit, 195 four-bit), 318 palettes
  and 253 reserved video-memory areas.
* **TSQ** holds replacement frames for animated textures: 117 frames in 12
  files, and 2 empty files. 111 match a texture in their stage's TXD in
  number, size and depth. The other 6 are not assigned.
* **Mesh faces** are 36 bytes on both platforms. On PS1 a face names a
  texture, a palette and four texture coordinates. On all 15,069 faces of the
  eight stages the texture exists, the coordinates fall inside it, and the
  palette has the right size for its depth.
* **Fighter palettes** are a count and 15-bit colors. 50 of 58 table entries
  were located in a bank on both. 48 are identical. The two Fire God entries
  share one palette, which adds the top bit and changes 5 colors. The other 8
  entries were not located.

Between 1,044 and 2,388 faces per stage have the same four corners on both
platforms. Most PS1 faces reuse an N64 face, and the rest were cut again.
Layouts are in [prism_textures.py](../../../tools/prism_textures.py). It reads
sizes only and writes no image.

### Scenery animation

118 objects and 4,996 steps are equal on both, value for value. Each step is
a full transform held for `wait(2)`, one dispatch. For drawing in between:

* 1,017 of 4,761 neighbouring steps turn more than 10°. Blend the rotation,
  not the nine matrix numbers.
* 42 of 117 loops jump more than 100 pixels when they restart. Those need a
  cut, not a blend.

### Camera and projection

| Case | Camera state and matrix | Cause |
|---|---|---|
| Fixed and following camera | Identical, 240 cases | – |
| Curved sections, settled | Up to 29 px and 37/4096 apart | PS1 sine is off by up to 107/4096, N64 by 1 |
| Curved sections, while turning | Up to 82 px and 41/4096 apart | The same, during the blend |
| Projected point | 746 of 1,009 points differ by 1 px | PS1 rounds down, N64 toward zero |

These are **Bounded**, with a software model of the PS1 geometry unit that
was never compared with hardware. The path-driven camera mode was not
compared. The camera moves once per step and by fixed limits, so it slows
with the game.

## 3. Interpolation experiments

[prism_interpolate.py](../../../tools/prism_interpolate.py) is an original scene:
a runner that jumps, turns the view, strikes and crosses a warp, using the
movement and wait rules above. The simulation never sees the display. Time is
exact, so "same" means identical.

| Display | Simulation trace | Largest move per frame | Frames inside a warp | Same, warps not marked |
|---|---|---:|---:|---:|
| 30 | same | 9.00 px | 0 | 0 |
| 60 | same | 4.50 px | 0 | 20 |
| 120 | same | 2.25 px | 0 | 60 |
| 144 | same | 1.88 px | 0 | 90 |

All 88 events fired once, in order, 2 to 2.33 retraces after their step.

What does not work, measured in the same scene:

* **Running the original draw pass for every displayed frame.** Actors run
  at double speed at 60 FPS and four times at 120.
* **Blending rotation matrix elements.** A quarter turn shrinks the object by
  29% halfway. 22.5° costs 2%.
* **Predicting ahead** to avoid the delay. Landings and take-offs overshoot
  by up to 23 pixels.

The price is one step of delay, 33 ms. If a step comes late, the picture holds
its last state. In a synthetic slowdown pattern 192 of the 144 FPS frames were
held with a two-retrace delay, 24 with three and none with four. A native
build that paces itself evenly needs only two.

This demonstrates the method on a synthetic scene. It is not the game and
not a native renderer.

## 4. Cross-platform differences

| Subject | Status | Class | Why it matters |
|---|---|---|---|
| **Wind enemy** | New. PS1 has one more spawn (type 3, x −18,161, y 744). N64 keeps an empty pair of commands where it would be | Behavioural | Enemy count. Shifts the slot number of the 5 later spawns |
| **Bridge collision** | Resolved to records: 4 of 60 blocks, flags of 3 of 49 floors, 12 of 35 triggers, 1 extra PS1 trigger. Floor shapes are equal | Behavioural | Movement and hazards near those records |
| **Bridge scene** | Resolved: PS1 adds 9 objects and lacks 1, all between x 31,840 and 32,800. That renumbers objects, which explains most trigger edits | Structural | Anything that stores object numbers |
| **Sub-Zero phase 7** | Narrowed. N64 has four crouch-height frames, PS1 points the entry at phase 8. No direct user found on N64 | Cosmetic if unused | A computed selector could still reach it |
| **Camera and projection** | Resolved except for path mode | Presentation | Pick one platform's math for curved sections |
| **Enemy decisions** | Paired. 561 table slots, 108 routines, all level and chance rows agree. 108 distance, 68 level and 3 lock cases match in execution | Equal, one gap | Reaction row 0 is one word shorter on PS1. Nothing shows the missing slot is used |
| **Late frames** | Resolved in the model | Platform-specific | PS1 slowdown is coarser |
| **Resource numbers** | Known (Prism I). Descriptor offsets differ for 6 of 60 fighter table entries, all in the two re-encoded banks | Structural | Substitution tables need one column per platform |
| Edited Bridge stretch in play, bodies of the 108 routines | Open | Insufficiently understood | §7, §8 |

11 of the 12 collision files now agree table by table and record by record,
which is stronger than Prism I's comparison of undivided files. Nothing here shows which Bridge or Wind
version is older.

## 5. Implications for high-framerate rendering

1. **Keep the step at two retraces** and pass the dispatcher the same charge
   of 3 ticks every time.
2. **Split movement from drawing.** This is the one structural change the
   original code forces.
3. **Snapshot after each step**: position, camera, scenery transforms, pose,
   and a counter that rises on every cut. Draw between the last two.
4. **Blend** positions and camera linearly and angles the short way round.
   **Do not blend** pose, facing, palette, visibility, or animated textures.
5. **Mark cuts.** Respawns, doors, camera mode changes and scenery loops all
   jump. The original has no cut flag. In 1,926 steady moves of the Temple
   run and 487 of the Wind demo, only 18 were not plain velocity, so a move
   the velocity does not explain is a workable automatic hint. It is a
   **Hypothesis** for other scenes.
6. **Never test contact on drawn positions.** They lag by up to one step.
7. **Give undrawn loops a fixed pace.** The original runs them at CPU speed.

**Real 60 Hz gameplay is a different project.** It would need new values for
every `wait` of 3 or less (486 sites), odd phase lengths that the player
rounds, all gravity and velocity steps, combo windows, camera limits, spawn
delays and rate timers, and new evidence that contact still meets the
intended poses. Nothing in this campaign attempts it.

**For Delta VI.** The useful seams are a dispatcher that takes its charge as
an argument, an integration function apart from drawing, and a retrace
service that owns the clock, pad edges and demo tape. We did not add native
code. [Delta VI](../delta/delta6.md) merged while this report was in review. Its host
timing fixture uses the same policy: 30 steps per second, interpolation in
presentation only, and a cut at each teleport. New for it here are the
measured movement rule and the fact that the original moves actors while
drawing.

## 6. Implications for Randomizer compatibility

| Area | Finding | Consequence |
|---|---|---|
| Items | 84 records agree (Prism I). Pickup contact is per dispatch | Slot plans carry over. Patch sites do not |
| Inventory | The two clocks stop under different conditions around the inventory | Do not use the clock to order or seed anything |
| Stage progression | The stage number is written and read by paired code. Save and memory-card formats were **not** compared | Keep progression in the Randomizer's own terms |
| Enemy placement | 9 of 10 streams equal, command for command. Wind differs by one | Identify a spawn by stage and position. A spawn number means different enemies in Wind |
| Enemy types | Type numbers agree. Behaviour tables are equal | A type swap means the same thing on both, subject to the Wiki's resource limits |
| Bridge | Object and trigger numbers differ | Resolve them per platform |
| Resources | File numbers and some offsets differ | Logical names, one table per platform |

**Seeds.** The engine's random word absorbs the pad on every retrace and is
first set from a hardware counter. Its sequence depends on timing, load
speed and slowdown. The Randomizer's placement must come from its own seeded
generator, finished before play, and must never read or reset the engine's.
With that split a seed can give the same placement on N64, PS1 and a native
build. It cannot give the same fight.

## 7. Owner-assisted runtime tests

[Step-by-step instructions](prism2-runtime.md), with a read-only logger for
BizHawk and an analyser.

| Test | Evidence it gives |
|---|---|
| **1. Attract demos on both** | True share of 2, 3 and 4 retraces per dispatch, with identical input |
| **2. One busy Temple scene** | Slowdown in ordinary play |
| 3. Bridge near x 13,333 and 31,840–32,800 | What the edits do |
| 4. Wind at x −18,161 | The extra enemy |
| 5. Varied N64 fighting | Whether phase 7 is ever used |
| 6. Console capture | The only true slowdown figure |

## 8. Prism III roadmap

1. **Measure both platforms' cadence** (tests 1 and 2). It decides whether a
   native build should offer slowdown at all. *Owner decision: steady 30 Hz
   only, or an optional console-like mode.*
2. **Pair the strike and contact code.** Run `8002BA04` and its PS1 partner
   on the same poses. This is the largest untested part of gameplay parity.
3. **Execute more of the 108 decision routines** on both, starting with those
   that read distance and difficulty.
4. **Render one synthetic stage** through the decoded PS1 face, texture and
   palette rules, to test the format reading without game media.
5. **Compare path camera mode** and check the geometry model against a PS1
   emulator, if allowed.
6. **Compare save and memory-card progression** for the Randomizer.
7. Locate the last 8 fighter palettes and the 6 unmatched TSQ frames.

## Verification

| Check | Result |
|---|---|
| Bounded and static tools above | All internal checks pass |
| `tests.test_prism2`, `cadence_test.lua` | 20 tests and the logger test pass |
| Emulator repeatability | 5,000 retraces identical with the same settings |
| N64 baseline | See the PR. No N64 build input changed |

Not performed: any PS1 emulator or console run, any calibrated N64 timing,
the BizHawk logger inside BizHawk, animation interpreters in paired
execution, contact in paired execution, path camera mode, save formats, and
any image comparison by eye.
