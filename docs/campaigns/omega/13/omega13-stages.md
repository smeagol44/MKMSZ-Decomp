# Omega XIII · Stage contact processes

## One solid block, two independent contact tests

The [scene file layout](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md)
and resident [stage collision](../../../../src/n64/resident/combat/stage_collision.c) agree on the
first counted array. A [Block](../../../../src/n64/include/scene_block.h) occupies 60 bytes.
Resident 80025498 uses its actual width in X and Z, its height above
the bottom Y, and flag variants. The Fire overlay also reads this list
through 802E729C. The equal stride of later scene triggers does not
make them interchangeable.

The class 0x23 request at Fire 802ED39C launches the
[opponent wall scan](../../../../src/n64/overlays/fire/fire_wall_contact.c). The other class
0x23 request at 802ED14C runs a different process. At 802EF538 the
lookup asks for exactly class 2, skipping a missing result. It needs a
live actor and bounds at sampling time. For each of seven signed halfword
indices at Fire 802F10D0, it uses just the block's X and Y. There is
no enable byte, depth gate or variable size in this test.

* Subtract and add 24 in 24.8 units to form the horizontal actor box.
  Vertical bounds use the [fixed helpers](../../../../src/n64/resident/mixed/actors.c), then subtract
  twice actor +D8 in whole units. Convert each edge with arithmetic
  right shift by eight. The wall spans X ±42 and Y−42 through Y.
  Overlap includes equality on all four sides. Health must be nonzero.
* Full vertical coverage selects 80051280. Other contacts select
  80051450. Keep the extra top comparison in the original stack reads.
  Render bit 0x10 clears for a center left of the wall and sets at
  equality or to the right. Both sides apply damage then install the
  reaction, even on the lethal path. Moving these calls outside their
  individual arms changes the linked control flow on GCC 2.7.2.
* For kind 10 the installer clears actor flag bits 0x2020. The
  replacement entry takes over the same controller, resets the stack
  pair to controller +620 and sets a one-tick wait and +6BE bit 4.
  The preexisting +6B2 value survives. This agrees with the
  [collision transfer research](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md).
  This probe observes installation, not execution of the replacement.

### Damage belongs to the scanner

[8002E1FC](../../../../src/n64/resident/combat/segment_wp_8002e1fc.c) mutates a caller-owned
unsigned halfword in place. Action 0x504, kind 0x1D, controller +6BC
bit 0x4000, or a nonzero 8009F740 for the player can zero it. Actor
+64 bit 0x800 and controller +6BC bit 0x2000 halve it independently
with truncation. The health subtraction narrows to a halfword before
the signed comparison with zero. A nonpositive result is clamped to
zero and returns 0x8000. The other path returns 0x4000. Some older
callers declare a signed pointer and discard the return. This finding
describes the callee and the verified call sites here.

The wall scanner initializes **12 once at entry**. On synthetic input,
the first target halves it to six. A replacement class 2 with no
mitigation loses six too. The effect can outlive the target because the
word lives on the waiting scanner's stack. Restoring 12 each iteration
would alter original behavior.

### Clone and wait audit

After the sound request, +6F4 through +708 hold the wall edges in 24.8
with 0xD800 added to each Y, then zero and eight. The class 0x35
clone for 800604CC inherits these. Fire 802EF8E0 stores the **player**
actor from 802E73DC at returned base +6E0 in the delay slot of the
60-tick wait. The newly damaged actor can be different. The return
value has no further use in this process. See the
[target access rule](../12/omega12-low-access.md).

Run `python3 tools/run_trace.py fire_walls "$ROM"`. This executes original
instructions with private copies of files 9D and 3A, real bounds,
lookup, damage, replacement and clone calls, synthetic actors and
controller links, and a stub for sound. It checks the four overlap
edges on all seven records, facing equality, zero and lethal health,
the ordered sound and store, the success package, an empty free head
with a writable low page and the same failure with a protected page.
The last case requires a four-byte attempted write at effective
address 0x6E0 and no committed change. Neither mapping predicts
hardware behavior or proves gameplay exhaustion.

For completing stores the probe resumes directly after the wait with
the scanner registers preserved and the target unlinked. It detects
no further read from either controller, the sampled actor or low memory
before the two-tick wait. With unchanged stock block centers, minimum
X separation is 383 units and each contact admits a radius of 66.
The cached actor box cannot overlap another such wall. This argument
does not cover arbitrary repositioned blocks. A subsequent lookup
uses the replacement. The experiment models no intervening scheduler
traffic or live gameplay route.

### Extent and reproduction

The pre-campaign Fire extent 802EF538–802EF914 ends with the jump
back to 802EF564 and its delay slot. The seven restore and return
words through 802EF930 belong to the same frame. The
[work package checks](../../../../tools/workpkg.py) found an epilogue with
one final delayed return, no static references into the jump delay
or epilogue, no ownership clash, and the next entry at 802EF930.
The linked 1,016 bytes include that tail.

```sh
python3 tools/trial.py "$ROM" fire_wall_contact fire_omega_802ece30 stage_collision
python3 tools/run_trace.py fire_walls "$ROM"
```

## From installation to reaction

The separate callback tests in the same probe start the two selected
entries with both render states. They stub sound, preamble, wait,
kind conversion and phase playback. On the returning preamble path
[80051280](../../../../src/n64/resident/combat/segment_wp_80051280.c) delays eight ticks, passes
±0x56666 through the stock horizontal velocity setter to actor +14 and
+58, then requests primary phase 32 at period six. This agrees with the
[stumble analysis](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Player-Actions-and-Special-Moves.md).
The sign depends on render at **resume**. The actual
[preamble](../../../../src/n64/resident/combat/reaction_preamble.c) can invoke 800533C8 when
controller +6B2 is live, so reaction installation alone does not
guarantee that step. [80051450](../../../../src/n64/resident/mixed/segment_8005.c) passes no
such override and goes into [airborne motion](../../../../src/n64/resident/actors/reaction_motion.c)
with the two stack arguments four and 30. The test stops at that call.

## Can the class-2 jet scanner damage a stale target?

[The two Fire jet processes](../../../../src/n64/overlays/fire/fire_contact.c) now carry separate
names. Their register bindings and initial phases are unchanged. Wind
802EFB68 is unrelated. See [Omega II](../02/omega2-flame.md) for the origin
of the phase constraints and the distinct mutable damage words.

Fire 802F02A8 retains the class-2 controller and sampled box across
the center's eight-tick wait, burst and 160-tick wait. It can then
read a **new** set of active jet indices. The horizontal actor-center
window for triggering the first wait has radius 128 + 24. Each later
jet has radius 40 + 24. Across four center rows and all three index
words of every one of nine [stock subtype-three events](../../../../src/n64/overlays/fire/fire_event.c),
including zero placeholders, the minimum distance is **1,443**.
These windows cannot intersect at the sampled X. The short-circuit
test therefore excludes a later read of the old controller's health
even if that controller has disappeared.

The probe unlinks the target during the first wait, substitutes each
event package with all three mask bits enabled, stubs the burst and
checks all 36 continuations for reads from the old controller. There
are none before the next two-tick wait. This does not establish a
general actor lifetime across a yield. It relies on the cached X and
the stock scene coordinates. The step after that short wait performs
a fresh lookup.

```sh
python3 tools/trial.py "$ROM" fire_contact fire_omega_802ece30 fire_wall_contact \
    bridge_zones bridge_frame_hazards segment_wp_80051280 segment_8005
python3 tools/register_constraints.py
```

## Earth slot 6 controls the boss lift

The [Omega XI scheduler probe](../11/omega11-actors.md#earth-file-30-slot-6)
identified the shared slot 6 actor. The [held reconstruction](../../../../experiments/omega13/overlay_earth_802EF3F0.c)
and [new probe](../../../../tools/traces/stages/trace_earth_lift.py) explain why the process
persists. The actor at fixed X 0x238D00 belongs to the interaction.
The mechanism itself moves **four mesh regions, floor 11 and three
solid blocks**. This identifies the slot's use without assigning an
artwork identity.

* [Setup](../../../../src/n64/overlays/earth/earth_omega_802efbe4.c) records region DD's unshifted
  Y. With 802F5520 clear it subtracts 800 from regions DD–E0, floor 11
  and blocks 46, 33 and 47. Their strides are 72, 184 and 60 bytes.
  Region DD starts at Y 2,979 after the subtraction, floor 11 at
  2,936. On entry 802EF3F0 also adjusts the blocks' Y and height in
  opposite directions by eight and narrows block 33 by 76.
* While the award byte is clear, a player beyond X 0x2309C6, render
  bit 0x10 clear, action 0x303 and input bit 2 set receives request
  22 at [the player dispatcher](../../../../src/n64/resident/combat/player_dispatch.c). The
  mechanism writes pickup state 0x30C. It waits for action 0x30C
  under the same position and orientation test or the award byte.
  The actor phase then plays at period four and the pickup state clears.
* The ordinary stroke starts with a 16-unit step, increasing by four
  per iteration, clamping to the saved Y. With no boss contact it waits
  120 there, restores the window and then returns by two units on each
  of 400 iterations. The eight records preserve their relative offsets.
  On return [802EF288](../../../../src/n64/overlays/earth/earth_wp_802ef288.c) reads the moving
  **floor** height. The resident decision, approach and attack code call
  this same Earth-only address. Absolute vertical distance below 100
  with trigger 9 active disables the trigger, writes 0x400 to 80111E0C
  and requests [a child](../../../../src/n64/multi_scope/stage_waits.c). The child waits for
  player Y above 0xF0000 before writing 32 and rearming. The purpose of
  that window parameter remains open.
* [800664C0](../../../../src/n64/resident/world/segment_wp_800664c0.c) uses the **region**, not
  floor 11. The selected region is DD. Require whole-unit X distance
  below 166. Add pose 1 Y scaled by 224/256, truncated by arithmetic
  shift, to the boss actor Y. Contact requires adjusted whole Y less
  than region Y plus 20. When active this test installs
  [8006AFA4](../../../../src/n64/resident/combat/segment_wp_8006afa4.c) and returns one. In the
  synthetic first-step hit the lift immediately reverses, giving a
  net displacement of 14 at the first yield. Its eight return steps
  never reach the fallback camera restore at counter 90. The camera
  stays at scale 0x480 in this isolated experiment. The boss and other
  camera controllers are outside the list, so the experiment cannot
  establish a stuck camera in play.

### Two damage contracts

The lift reaction uses the [Earth boss damage path](../../../../src/n64/resident/combat/segment_wp_8006ac7c.c),
independent of the mutable halfword in the Fire test. Base amount 20
becomes 30, 25, 20, 15 or 10 for difficulty inputs zero through four.
The general formula is
`max(1, (amount * (6 - difficulty)) >> 2)` with signed shift. Below a
third of the table health, the decision limit becomes one. On lethal
damage action 0x300 preserves one HP. With render bit 0x10 clear,
X ≤ 0x1C12FF also preserves one HP. With that bit set the gate is
X > 0x220700. Else the current boss restarts directly at
[the finish entry](../../../../src/n64/resident/world/earth_encounter_end.c). Another process
installs it on the boss. The incoming action is tested before the
reaction can set 0x503.

The test isolates the actual waiting owner from the partial selector-5
scene, supplies inputs and the expected player action, then runs stock
scheduler and animation instructions with audio stubbed. Actor and
pose inputs for the boss are synthetic. Separate slices check the
reaction restart, with sound, pan and pose calls stubbed, and the
lethal boundary from both controller contexts. This covers mechanism
and transfer, without claiming a gameplay route or damage timing.

### Slot 6 releases

The [extended scheduler probe](../../../../tools/traces/stages/trace_earth_rope.py) distinguishes
a release **call** from a reclaimed slot. With the forced award,
the texture busy halfword clears. The palette takes a different path.
At 802EF494 the direct [palette_new](../../../../src/n64/resident/render/resources.c) call supplies
a handle without incrementing a cache reference. The owner later
calls **palette_release**, which decrements the cache. With the clean
cache in this fixture, handle 0x144 has selector 0xC4 and an empty cache
row before teardown. Afterwards the signed reference count is −1,
source and cached handle are still zero, the palette is still active
and the selector size is still 256. An isolated cache reset zeroes
the reference without clearing the handle. A direct free clears the
handle and size. These last two calls are comparisons outside the stock
teardown. The experiment does not establish cumulative exhaustion.
Do not replace the original release or assume that the [Water
spiral's direct free](../../../../src/n64/overlays/water/water_spiral.c) has this behavior.

### Why 2,036 exact bytes stay excluded

The pre-campaign extent ends at 802EFBB0. Thirteen detached epilogue
words restore the 0x40 frame at the loop back to 802EF5AC. The
work-package checks found no references to the delay or restore, no
overlap and the next entry at 802EFBE4. The compiler reproduces all
2,036 bytes. The trial binds a2 and a3 for setup and the stream offset,
and s3–s5 for the window cursor and constants. It has no matching
credit.

The [encounter gate](../../../../src/n64/overlays/earth/earth_encounter_gate.c) launches this
process directly at selector 4, but selectors 1–3 can reach the same
call after ordinary opponents and a separate flying-monk encounter.
The [later lift](../../../../src/n64/overlays/earth/earth_omega_802f1368.c) can launch it at
selectors 5–8 after the first lift's short startup path. The partial
selector-5 scene has 56 free actors after five dispatches. That
measurement cannot bound the delayed gate. A zero actor at 802EF4D8
would still be passed to list insertion and animation. A verified
store attempt alone is insufficient. The remaining need is a bound on
live and abandoned actors up to the delayed encounter handoff, including
pickup batches, effects and any interrupted owners.

```sh
python3 tools/run_trace.py earth_rope "$ROM"
python3 tools/run_trace.py earth_lift "$ROM"
python3 tools/workbench.py --rom "$ROM" check overlay_earth 802EF3F0 802EFBE4 \
    experiments/omega13/overlay_earth_802EF3F0.c
```

## A live list and an empty cache can coexist

[The stage probe](../../../../tools/traces/stages/trace_stage_handoff.py) follows the resident
scheduler, mapped transition and loader dispatch to the **next entry**.
It checks Temple through Bridge in stage ID order 0 → 1 → 3 → 2 → 5 →
4 → 8 → 9 → 11. These are eight separate initialized fixtures. The last
seven start transition with two other controllers and a nonzero fade
request. Input, control reset, audio and display calls are substituted.
A class 0x101 fade is requested after a 30-tick wait. The code polls
the class, regardless of the result of the request. It then sanitizes
inventory and publishes the negative mapped ID. The dispatcher normalizes
the ID before selecting the loader.

Temple starts instead at the real watcher with synthetic position inside
two decoded triggers and action 0x308. Its controller launches transition
without releasing its actor. At the first dispatcher boundary no player
pointer remains, but the active actor still matches the inherited slot.
At the next loader the cached palette source and reference count are
zero while the actor is still listed and both resource slots are busy.
There is no inference about survival **through** that loader or about
normal play. Controller removal, actor removal, cache reset and backing
slot release are four separate events.

[Brightness](../../../../src/n64/include/draw_brightness.h) links the 0x101 waits to
[vertex scaling](../../../../src/n64/resident/render/segment_wp_8001d754.c) via the first halfword.
The setter and both fade pairs traverse 577 entries. Each complete pass
waits two ticks. A terminal value ends the process immediately even in
the middle of the table. Only stage fade-in clears the table first.
Injected panel values 1 and 127 respectively became 65529 and 135 on
decreasing and increasing passes. Neither direction clamps. The tests
check both outside guards. The other 576 elements have no inferred
screen layout.

### Three further exact trials withheld

[Actor pressure checks](../../../../tools/traces/stages/trace_stage_actor_holds.py) use original
code with synthetic pools and controlled calls. They isolate the release
logic from world motion. In the two Earth monk children the controller
inherits an actor and a link to its parent. Construction replaces the
actor slot. With no free actor the slot becomes zero, and cleanup still
reads through it at 802ED2FC or 802ED73C. With reads allowed and the
parent's live resource IDs deliberately planted at low address 0x9C,
the child frees the parent's slots instead of its own. With a valid
actor, the effect also avoids unlinking a successor when its parent link
has already been cleared. The probe models the replacement stores at a
wait. It does not claim a real timing window for the injected failure.

Temple 802EF6DC would store through zero at 802EF768 and proceed to
list insertion with a zero actor. On successful construction, leaving
the watcher triggers direct palette free followed by reference release.
A synthetic second holder keeps a cached reference while the backing
slot becomes free. Acquiring for a different source can reuse the slot
and count that residual reference. This differs from the transition
case above. Neither pressure nor an extra holder has been demonstrated
during ordinary play. These trials add **zero** coverage.

```sh
python3 tools/run_trace.py stage_actor_holds "$ROM"
python3 tools/run_trace.py stage_handoff "$ROM"
d=experiments/omega13
python3 tools/workbench.py --rom "$ROM" check overlay_earth 802ED05C 802ED364 \
    "$d/overlay_earth_802ED05C.c" --ld "$d/earth_monk.ld"
python3 tools/workbench.py --rom "$ROM" check overlay_earth 802ED364 802ED7A4 \
    "$d/overlay_earth_802ED364.c" --ld "$d/earth_monk.ld"
python3 tools/workbench.py --rom "$ROM" check overlay_temple 802EF6DC 802EF890 \
    "$d/overlay_temple_802EF6DC.c"
```
