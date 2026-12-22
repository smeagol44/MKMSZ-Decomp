# Omega XV · Other functions recovered with the same method

[Campaign report](omega15.md) · [Collision](omega15-collision.md)

Fourteen functions outside the seven became exact with the same two tools:
guest records for unchecked allocations, and the GCC source forms below.
All are in production units.

| Function | Bytes | Unit | Earlier hold |
| --- | ---: | --- | --- |
| 80044CB4 | 728 | [partner_sequences](../../../../src/n64/resident/combat/partner_sequences.c) | partner read after a wait |
| 800453C8 | 768 | same | nonmatching |
| 80045A0C | 516 | same | partner read after a wait |
| 800469B0 | 740 | same | nonmatching |
| 80046C94 | 736 | same | nonmatching |
| 80056420 | 404 | [uppercut_particles](../../../../src/n64/resident/combat/uppercut_particles.c) | unchecked actor |
| 8005A198 | 580 | [player_trail](../../../../src/n64/resident/actors/player_trail.c) | unchecked actor |
| 8005F6D0 | 1,168 | [floor_hold_effect](../../../../src/n64/resident/combat/floor_hold_effect.c) | nonmatching |
| 80060A3C | 728 | [segment_wp_80060d14](../../../../src/n64/resident/actors/segment_wp_80060d14.c) | unchecked actors |
| 80062010 | 644 | [segment_wp_80061fb0](../../../../src/n64/resident/unclassified/8006/segment_wp_80061fb0.c) | unchecked actor |
| Earth 802ED05C | 776 | [earth_monk_effects](../../../../src/n64/overlays/earth/earth_monk_effects.c) | wrong handles on exit |
| Earth 802ED364 | 1,088 | same | wrong handles on exit |
| Earth 802EF3F0 | 2,036 | [earth_boss_lift](../../../../src/n64/overlays/earth/earth_boss_lift.c) | unchecked actor |
| Temple 802EF6DC | 436 | [temple_slot6_actor](../../../../src/n64/overlays/temple/temple_slot6_actor.c) | unchecked actor |

## The six partner attacks

80044CB4, 800453C8, 80045A0C, 800469B0, 80046C94 and 80047E10 share one
shape. The attack starts a class 0x800 clone, writes its own controller to
the child's +680 and waits two ticks. In that wait the child is expected to
publish its actor in the parent's +648. The attack then makes the partner's
controller current, selects a stream on it and restores itself.

* The first four stores go through the clone result without a test. The
  parent link sits in the delay slot of the wait.
* The partner is read as `parent->+648`, then `partner->+4`. If the child was
  never made, +648 still holds what was there before. With a zero word there
  the read is of guest address 4.
* Four of them also start a class 0x100 `model_launch_green_quads` child and
  write its position to +6F4, +6F8 and +6FC, again without a test.
* On release +648 is cleared **before** the partner entry is installed. The
  partner is taken from the local copy.
* After contact 800453C8 chooses the partner entry from 802ECD88. The strike
  test sets that word to 1 when the player blocks, so 80045048 follows a
  block and 80045104 a hit.
* 800469B0's only caller passes a value in a0. The body never reads it.

## Package effects

**80056420** builds a still actor from selector word FC4 of the bank at
80291C10 and keeps it until 802C18F4 is clear. It is the only one of this
group that releases both handles through the actor on exit.

**8005F6D0** runs on the floor the ice projectile found. The actor starts
0x12200 beside the source, on the side it faces. It is then moved inside the
floor by at least 0x4800 from the first and last floor points. For up to 188
passes it scans the four controllers 2 to 5. A fighter on that floor within
0x4800 gets the hold reaction 8004E728 with the pass number and the X. The
effect ends early once the last held fighter leaves action 0x624. A kind 12
fighter ends it with a particle burst instead. Three stock facts:

* A failed texture request releases the palette and then **continues** with
  the negative handle. A failed palette request exits.
* No path releases the palette after a normal run. Only the texture is
  returned. How often that costs a palette slot depends on the palette
  cache, which was not measured.
* 802E7DE8 is 1 from entry to exit. A fault or an early exit in between
  leaves it set.

**80060A3C** builds the pair that `animate_mirrored_companion` runs. The
primary comes from the selector, the copy from `actor_alloc`, and both are
used without a test. The copy goes in the list first.

**80062010** is the one-actor form of 8005FB60 for the bank at 8010BCF0. Its
side argument can be 0x4000, 0x8000 or a signed horizontal speed.

## Earth and Temple

The two monk effects test the selector result, then read both handles
through the possibly zero actor at the common exit. A failed request
therefore releases handle 0 and 128 instead of the acquired pair. The pair
leaks and another owner's texture 0 or palette 128 is released.

802EF3F0 and Temple 802EF6DC use the selector result without a test. The
wider demand question in [Omega XIV](../14/omega14-actors.md) stays open: a
detached suffix is a consequence of the forced failure, not a claim about
play.

8005A198 asks for eight copies of the player actor. A failed entry copies
the player over address zero and asks again on the next pass.

## Source forms that settled them

These are for GCC 2.7.2 at -O2. Each was found by a single changed statement.

* **Reuse one local for every clone result and for the saved controller.** The
  allocator gives the shared pseudo a saved register and emits the extra copy.
* **Reuse the selector pointer for the offset it points to.** `selector = (u32
  *)*selector; stream = bank + (u32)selector;` settled 80056420, 8005F6D0,
  80060A3C and 80062010. A separate offset variable leaves two registers
  exchanged.
* **`a & b` between two `!=` tests** keeps two `sltu` and an `and`. Written as
  `if (!(...)) continue;` the compiler folds it to an `or`. Use the positive
  condition.
* **Move the first use into a full expression.** In 8005F6D0,
  `scene_floors[floor_index].y` before `floor = &scene_floors[floor_index]`
  loads the table pointer early, as in the stock body.
* **Assign the target after the test that can leave.** `if (kind == 12) {
  target = found; goto cold; } target = found;` puts the copy in the delay
  slot.

## Probes and limits

`trace_unchecked_records` (48 cases), `trace_unchecked_stage_records` (15) and
`trace_unchecked_effects` (75) run the stock instructions with the pool
filled, with a writable low page and with a protected one. They compare
**every** low byte the function itself touches with the fields named in C.
They force the empty pool. They do not show that play can reach it, and
they do not say what a console does with address zero. Position, input,
strike and resource services are modeled.
