# Omega XII — Raw quads on the controller stack

The two [builders](../../../../src/n64/resident/render/model_effects.c) address part of the
[Omega X effects hold](../10/omega10-effects.md). Both names describe the
geometry in the model's local coordinates. The placement, ownership
and exact stores are established. Neither actor availability in live
play nor a particular outcome of a low access is established.

## Inputs and lifetime

At 80043EB0 and 80044964, the [projectile](../../../../src/n64/resident/combat/enemy_ground_specials.c)
and [paired launcher](../../../../src/n64/resident/actors/package_effects.c) pass the entry
addresses to the class 15 hex clone allocator, with a wait between
requests. The three consecutive inherited words at controller +6F4,
+6F8 and +6FC are signed XYZ shifted right by eight. Here +6F8 carries
integer bits despite the pointer view used by other controllers. The
low bytes of +704, +708 and +70C supply RGB. The controller reads the
shared blue increment (802C0FF4), radius increment (800C244C) and
signed iteration count (802E8224) before acquiring a palette. It reads
the starting radius (802909E8) after successful acquisition. Other
controllers can change these globals before entry.

[Earth 802EDC34](../../../../src/n64/overlays/earth/earth_flying_monk.c) also calls 80061220
directly. Its Y value minus 0x8000 is stored in +6F8. The callee consumes
no incoming argument register. Removing the old extra argument preserves
all 132 Earth bytes. This route starts at zero radius, adds 15 and
subtracts 24 from blue for ten steps. The projectile's first request
uses radius 128, step −8, blue step 4 and six iterations.

The XZ builder at 80060E68 and XY builder at 80061220 split two faces
at X zero, with different winding and UV order. Each has four RGB
triples per face. Only corner zero gets byte 3 set to 0x3E. See the
[renderer](../../../../src/n64/resident/render/model_quads.c) for the separate alpha source, the
four packed UV halfwords and consumption of the low byte at descriptor
+39. Both constructors set bits 0x60 of the texture 600 flags
(802E83F0 + 600 × 16), install palette index minus 128 and write a
halfword from the player layer at descriptor +38.

After insertion the actor refers to the live controller frame through
each wait. The geometry and blue channel change **before** each wait
of two ticks. Blue wraps to eight bits. Zero or negative counts still
insert and remove a successfully allocated actor. The normal path
removes the actor before exiting the controller. The stale descriptor
word then belongs to a free actor. No use after removal is required.
This assumes a valid player and current controller and ordinary
resumption with intact frame and list membership. Forced cancellation
and exceptional teardown are outside the test.

## Allocation attempts

The stack offsets below are relative to the incoming SP. The first
operation is a word store of the descriptor address to actor +98.
The second is a halfword store of 0x80 to actor +8C in the delay slot
of a zero test. Addresses and offsets are hexadecimal.

| Entry | Descriptor | Word PC | BEQ PC | Halfword PC |
|---|---|---|---|---|
| 80060E68 | SP − E0 | 800610A4 | 800610AC | 800610B0 |
| 80061220 | SP − 78 | 80061460 | 80061464 | 80061468 |

The real allocator at 800245A4 can return zero. If the first low store
completes, the branch still attempts the second. If both complete, the
branch goes directly to the controller exit call. There is no list
operation, wait or further use of that actor. A negative palette result
exits before actor allocation and flag updates. These sites are subject
to the [conditional target-access review](omega12-low-access.md).
No successful low-address mapping, exception or exhaustion in play
is inferred. Recheck both slots and the complete linked bodies if
the toolchain or inputs change.

Run `python3 tools/run_trace.py model_effects "$ROM"` with the research
dependencies. For each entry, the probe executes stock code with a
one-actor and empty free list, each with a writable low page, a protected
page, and protection enabled only at the branch. The last configuration
isolates the second attempt. The probe decodes the two instructions
against live register values, checks the first result at the second
store, compares the low page, rejects low reads and checks the fault
address, width and value on protected runs. Three more cases per entry
cover palette failure and counts 0 and −1. Palette acquisition and waits
are stubbed. The allocator, transform and list operations execute and
each completed run stops at controller exit. The separate
[raw model probe](../../../../tools/traces/render/trace_raw_model.py) exercises the stock
consumer on the first builder's live frame.

## The 64-piece relative remains an experiment

For 80061700 the [reaction launcher](../../../../src/n64/resident/combat/launch_reactions.c) provides
an owner controller in the clone's +714 word. It can immediately reuse
the parent's word. The child reads its own copy, clears the owner's
+654 halfword for kinds other than 11 **before** checking 800A1620,
then uses that global to serialize access to shared faces, colors and
velocities. Both lower corners of each piece share their XY position
and packed UV. Preserve the repeated stores.

The probe adds eight synthetic cases for kinds 10 and 11. Each uses
a successful allocation and three empty-list cases. Audio and random
calls are stubbed. At 80061BD0 the word is incoming SP − A8. The
80061BD8 zero test has the 0x80 halfword store at 80061BDC in its slot.
When both empty-list stores complete, execution skips the entire
animation and still checks the owner's actor. Success runs 60 waits
of two ticks each. Both routes retain the kind 11 actor and controller
and remove both for the other fixture. They clear the global before
exit. These fixtures keep the owner and its actor live and unchanged.
They cannot resolve cancellation, slot recycling or replacement while
the child sleeps.

Reproduce the [isolated draft](../../../../experiments/omega12/global_80061700.c)
from the repository root with the pinned toolchain.

```sh
python3 tools/workbench.py --rom "$ROM" check global 80061700 80061F44 \
  experiments/omega12/global_80061700.c --ld experiments/omega12/model_grid.ld --diff
```

The draft has the correct 2,116-byte length with 25 different words
and 18 instruction edits. The first difference is the placement of
the V accumulator clear. The other differences involve a0 and a1
allocation and store scheduling in the two UV paths. Expanding chained
corner writes and separating the row increments with tied inputs
avoided unrelated induction transformations. The initialized register
bindings are compiler experiments. This is uncredited pending both an
exact match and review of the owner lifetime.
