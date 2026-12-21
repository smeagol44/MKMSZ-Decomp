# Omega XII · Effect group construction

Global 8005EF5C–8005F368 adds 1,036 exact bytes and places the
15-entry switch at 800AD740. The 5f16fbc census has one unshared
range, no open edges and eight distinct switch destinations. The
[implementation](../../../../src/n64/resident/actors/effect_actor.c) uses the descriptive name
`effect_create_actor`. The old linker spelling remains for existing
callers. The [local result screen](../../../../tools/traces/actors/trace_effect_constructor.py)
finds 31 direct sites overwriting v0 before use, nine reaching another
call and one Fire branch overwriting v0 on both successors. Callers
consume the current controller's actor slot.

[Omega XI](../11/omega11-actors.md) documents group lifetime, failures
and the owner/follower schedule. The new result closes the remaining
unchecked owner-store issue under the [target address contract](../../../../src/n64/include/target_access.h).
It gives no extra lifetime guarantee for a supplied template. A nonzero
+6E0 must identify a live, readable actor disjoint from the allocator
result. A stale pointer into the free list would violate the copy contract. The duplicate inherits
+04 through +117, including the original bounds pointer. Its controller
follows the global owner via +714.

The owner path acquires a palette from the supplied pointer plus four
and temporarily selects texture mode by resource index. Indices zero
and 14 retain the incoming mode. Index two selects mode two. All
remaining arms select zero. The saved mode is restored even on a negative
texture return. The [Fortress test](../../../../tools/traces/stages/trace_fortress_mirror.py)
sets stage 9 and confirms that selector 8 with resource index two
uses file 93 slot 79, while selector 9 uses file 6A slot two.

## The final owner store

At 8005F2A0 a clone receives the actor. The constructor publishes
the result to 800B8D1C and to actor +04, even when zero. On failure
it removes the actor, clears current +6E0 and leaves palette and texture
busy. At 8005F2E8 it jumps to the epilogue with a word store of 1 to
owner +708 in the delay slot at 8005F2EC. Making this access volatile
moves it ahead of the jump and adds a nop in GCC 2.7.2. The separate
delay-slot form preserves the attempted store and its exact position.

The [probe](../../../../tools/traces/actors/trace_effect_constructor.py) uses real actor and
controller allocators. With a free controller the latch succeeds under
both page policies. Without one, the flat writable test mapping sees
a word store of 1 at 708 hex. With writes prohibited the protection
hook records the same address, size and value. Unicorn 2.1.4 reports
the jump destination as PC after this exception. The test checks
the branch, slot, source registers and attempted write directly.
No hardware EPC, low page mapping or occurrence in normal play is
inferred. The tests also cover all switch indices, the default and
the separate failures of both group paths.

```sh
python3 tools/run_trace.py effect_constructor "$ROM"
python3 tools/run_trace.py effect_ownership "$ROM"
python3 tools/run_trace.py fortress_mirror "$ROM"
python3 tools/trial.py "$ROM" effect_actor fortress_mirror
```

## Bridge attack and encounter exits

Two [callers](../../../../src/n64/resident/world/encounter_effects.c) recover another 1,292 bytes.
Neither depends on proving an available actor or controller. The [target
access rule](../../../../src/n64/include/target_access.h) applies to every unchecked use of
the constructor's result. It preserves the original failure path, including
all earlier effects. It cannot establish that a low address is backed.

* Global 8006D004–8006D204 is a child of the [Bridge attack](../../../../src/n64/resident/unclassified/8006/bridge_encounter_attacks.c).
  It uses the same mirrored object-nine anchor and a separate byte at
  800B9BB0. Even entries select file 55 index 16. A multiple of four
  also selects index 3 from the restored file 27. An odd first test
  has no intervening call or yield before the increment, so the second
  path always has a defined shift. Two empty GCC constraints preserve
  the X calculation before reloading for Y. Combining the palette
  locals costs a move.
* Global 8006D388–8006D694 consumes a pointer from controller +6F4
  and a one-based count at 800C2402. Each six-byte row holds signed X
  and Y offsets and unsigned wait ticks. The [Prison and Bridge parent](../../../../src/n64/resident/world/stage_exits.c)
  supplies 12 rows at 800A4CF0 and polls for zero. The [Earth parent](../../../../src/n64/resident/world/earth_encounter_end.c)
  supplies 13 at 800A4C98 and proceeds independently. Both branches
  select index 14 and request both random flips. Earth uses file 51 and
  adds a second sound on row three. Prison and Bridge use file 55.
  Each row restores the old base before a shake request. The [shake
  child](../../../../src/n64/resident/mixed/process_launch.c) replaces its actor word before use.

| Caller | Attempted operations after a zero result |
|---|---|
| Bridge attack | After the random draw, SW at 8006D1D0 to 14 hex, then SW at 8006D1E0 to 18 hex |
| Prison or Bridge exit | LHU at 8006D4C4 from 8C hex, SH at 8006D4CC to 8C, LW at 8006D4D4 from 2C for pan |
| Earth exit | Same operations at 8006D5A8, 8006D5B0 and 8006D5B8 |

The [82 caller cases](../../../../tools/traces/combat/trace_encounter_effects.py) execute the
stock constructors against real resource data with zero, one or 80 free
actors. They check both facings, counter wrap, each attempted address,
width and store value, page protection stops, audio arguments, request
order, restoration and wait lengths. They model the random sample,
audio and waits, without dispatching children. The constructor's earlier
owner failure has a separate test above.

## Earth can reuse its own anchor

Three more cases start the actual Earth exit at 8006B824 on a seeded
controller and dispatch through the child sequence. They run stock
pose streams 20 and 21 from file 50, owner animations, actor and
controller releases, shakes and random draws. External sound and XP
are stubbed, the accessory is absent and the WESS busy result keeps the
parent from rewinding the arena. No unrelated controllers run. Rows below
are dispatcher passes relative to the first request. The extra tick
input is set before each pass.

| Extra ticks | Parent removes actor | Row two | Row one | Final anchor |
|---|---:|---:|---:|---|
| 0 | 130 | 131 | 139 | Row two effect |
| 1 | 65 | 66 | 70 | Row two effect |
| 2 | 52 | 48 | 51 | Original actor |

With no extra ticks, the parent waits 80, then steps 25 frames with
two ticks per frame. The child needs 147 ticks for the entire table.
Removing the actor at 8006BBA4 returns it to the free list without
clearing the payload or the global at 802C1900. The next request reads
the old coordinates and then allocates that very slot. The last row
therefore uses the preceding effect's translated coordinates and
randomized facing. The initial pool storage remains accessible, but
the role of the object changes. Caching an actor snapshot across waits
would lose this behavior. Actual occurrence, interleaving with unrelated
allocations and the timing of the subsequent arena rewind in gameplay
are unresolved.

```sh
python3 tools/run_trace.py encounter_effects "$ROM"
python3 tools/trial.py "$ROM" encounter_effects effect_actor
python3 tools/register_constraints.py
```
