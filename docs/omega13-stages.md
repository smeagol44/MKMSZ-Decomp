# Omega XIII · Stage contact processes

## One solid block, two independent contact tests

The [scene file layout](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md)
and resident [stage collision](../src/stage_collision.c) agree on the
first counted array. A [Block](../src/scene_block.h) occupies 60 bytes.
Resident 80025498 uses its actual width in X and Z, its height above
the bottom Y, and flag variants. The Fire overlay also reads this list
through 802E729C. The equal stride of later scene triggers does not
make them interchangeable.

The class 0x23 request at Fire 802ED39C launches the
[opponent wall scan](../src/fire_wall_contact.c). The other class
0x23 request at 802ED14C runs a different process. At 802EF538 the
lookup asks for exactly class 2, skipping a missing result. It needs a
live actor and bounds at sampling time. For each of seven signed halfword
indices at Fire 802F10D0, it uses just the block's X and Y. There is
no enable byte, depth gate or variable size in this test.

* Subtract and add 24 in 24.8 units to form the horizontal actor box.
  Vertical bounds use the [fixed helpers](../src/actors.c), then subtract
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

[8002E1FC](../src/segment_wp_8002e1fc.c) mutates a caller-owned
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
[target access rule](omega12-low-access.md).

Run `python3 tools/trace_fire_walls.py "$ROM"`. This executes original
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
[work package checks](../tools/workpkg.py) found an epilogue with
one final delayed return, no static references into the jump delay
or epilogue, no ownership clash, and the next entry at 802EF930.
The linked 1,016 bytes include that tail.

```sh
python3 tools/trial.py "$ROM" fire_wall_contact fire_omega_802ece30 stage_collision
python3 tools/trace_fire_walls.py "$ROM"
```

## From installation to reaction

The separate callback tests in the same probe start the two selected
entries with both render states. They stub sound, preamble, wait,
kind conversion and phase playback. On the returning preamble path
[80051280](../src/segment_wp_80051280.c) delays eight ticks, passes
±0x56666 through the stock horizontal velocity setter to actor +14 and
+58, then requests primary phase 32 at period six. This agrees with the
[stumble analysis](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Player-Actions-and-Special-Moves.md).
The sign depends on render at **resume**. The actual
[preamble](../src/reaction_preamble.c) can invoke 800533C8 when
controller +6B2 is live, so reaction installation alone does not
guarantee that step. [80051450](../src/segment_8005.c) passes no
such override and goes into [airborne motion](../src/reaction_motion.c)
with the two stack arguments four and 30. The test stops at that call.

## Can the class-2 jet scanner damage a stale target?

[The two Fire jet processes](../src/fire_contact.c) now carry separate
names. Their register bindings and initial phases are unchanged. Wind
802EFB68 is unrelated. See [Omega II](omega2-flame.md) for the origin
of the phase constraints and the distinct mutable damage words.

Fire 802F02A8 retains the class-2 controller and sampled box across
the center's eight-tick wait, burst and 160-tick wait. It can then
read a **new** set of active jet indices. The horizontal actor-center
window for triggering the first wait has radius 128 + 24. Each later
jet has radius 40 + 24. Across four center rows and all three index
words of every one of nine [stock subtype-three events](../src/fire_event.c),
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
