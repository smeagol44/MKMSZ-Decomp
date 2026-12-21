# Omega VIII · Actor list insertion

[actor_list_insert](../../../../src/n64/resident/mixed/actors.c) at global 80024650–800246D4
(exclusive) now matches all 132 bytes under GCC 2.7.2 -O2. This closes
the [earlier fallback](../../tasks/task8b/W7.md#actor_list_insert-srcn64residentmixedactorsc).
The 00d9549 census records 75 distinct scoped direct call sites, including
80038D30 in the pickup manager and 8002F148 in actor setup. Both pass
an actor in a0 and the address of a list head in a1. The routine links
the actor and returns without supplying a result. It lies between
matched 80024604 and 800246D4, with a single return at 800246CC.

## Why the loop matches

The [canonical registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
and existing C already agreed on the order. The historical MKOBJ.C
implementations both check for an empty successor inside a traversal
and again at its continuation. Their ordering differs. The Trilogy ELF
at 8000126C takes a lower layer first and inserts before equal Y on a
layer tie. Windows uses the larger layer, then larger Y. Its direction
and tie behavior agree with the independent MKMSZ comparisons at
800246B4 and 80024680. The reconstruction keeps the project's
pointer-to-link traversal, including when the link is the head itself.
It needs neither a dummy actor nor a cast of the list head to an actor.

* A first null check guards the comparisons. A second at 8002468C
  precedes moving the cursor to the next link. Keeping both tests
  produces the jump into the lower comparison block.
* The [empty compiler barrier](../../../register-constraints.md) on the nonempty
  path prevents the incoming actor's layer from being hoisted out of
  that block. GCC emits both signed halfword loads for ordering and
  both unsigned loads followed by sign extension for equality. There
  is no hardware fence, register binding or explicit stack padding.
  Removing only the barrier gives 124 bytes and 29 differing word
  positions. The previous single-test loop emitted 88 bytes.
* The regalloc dump for the matching loop has four residual stack
  memory uses at sp + 4, 12, 20 and 28 decimal. They reserve 32 bytes
  without emitting any stack load or store. Omitting the barrier leaves
  two such uses at 4 and 12. This explains the frame of this reconstruction.
  It does not establish which source construct the original compiler saw.

## Replay

```sh
python3 tools/trial.py "$ROM" actors actor_spawn manager
python3 tools/run_trace.py actor_insert "$ROM"
python3 tools/register_constraints.py
make pickup-replay ROM="$ROM"
```

All 20 functions in the actors unit match. To inspect stack allocation,
preprocess with `cpp -P -undef -nostdinc -Isrc src/n64/resident/mixed/actors.c -o build/actors.i`,
then use the pinned cc1 with `-quiet -G 0 -mgp32 -mfp32 -mips3 -O2 -dg
build/actors.i -o build/actors.s` (prefix the compiler with qemu-i386
if needed). Inspect the function's `use` entries in `build/actors.i.greg`.

The [stock probe](../../../../tools/traces/actors/trace_actor_insert.py) checks all 720
permutations of six synthetic actors, 4,320 insertions including empty
heads. Signed 16-bit layer and 32-bit Y extremes test order, and two
different actors with identical keys test stable ties. Each call checks
the two distinct link updates, complete list, absence of frame accesses,
return and restored stack. Unicorn can report the same store twice at
a branch-likely destination, so the check compares the set of write
addresses, widths and values. It makes no timing or write-count claim.
The separate pickup replay exercises the maintained C in host fixtures
and the stock path in bounded emulation. Both checks assume valid list
storage and an unlinked actor. No allocator or scheduler hold changes.
