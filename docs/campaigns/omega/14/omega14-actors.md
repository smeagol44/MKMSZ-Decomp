# Actor slots across an animation step and an Earth wait

[Probe](../../../../tools/traces/actors/trace_actor_demand.py) ·
[Interpreter](../13/omega13-animation.md) ·
[Earth pickup and monks](../13/omega13-stages.md) ·
[Actor lists](../../../../src/n64/resident/mixed/actors.c)

Run `python3 tools/run_trace.py actor_demand "$ROM"` with the local
verified image and the research dependencies. All observations below
are bounded executions of N64 instructions.

## What the fixture controls

Use the partial Earth scene from the rope probe, selector 3, difficulty
2, all pickups available. That setup omits the stage palette color
edit, supplies upload space, a synthetic player and view, and stubs audio.
After five dispatches the active and free lists partition all 80 actors,
23 active and 57 free. Park existing processes. Start the
[gate](../../../../src/n64/overlays/earth/earth_encounter_gate.c) with a
direct class 0x15 clone. Supply cleared flag 802F5E38, player X
0x1B2778 and action 0x303. Supply 64 from 800650EC. The stage trigger,
monks, concurrent effects, boss execution and player AI are omitted.

During the first four-tick wait, reserve slots through 800245A4 and
step selected commands in the player's file 87 bank directly.
Use 11 at DB8, then twice restart 16 at primary slot 0x29.
These independent entries are a constructed sequence. No claim
that a normal animation executes these commands in succession.
The gate then requests 59 further waits totaling 294 ticks.
At tick 298 the gate launches its children. 802EF3F0 attempts a pop
and list insertion before the boss entry 8006A9C8. Track the pop,
insertion, two controller fields and list membership separately.
A process address can itself be recycled after the gate exits.

## Results

| Spare actors before scripts | Intervention | Observed outcome |
| ---: | --- | --- |
| 57 or 3 | Normal resource lookup | 11 consumes one slot, 16 consumes one then reuses it, slot 6 gets a third. The three-slot run uses the final actor. |
| 3 | Mark all dynamic palette handles busy | 11 still inserts its actor. Cache row zero holds source 800B1A24 with one reference and handle zero. The actor selector is FF80. The same three allocations succeed. |
| 2 | Protect the low page against writes | Slot 6 publishes zero. The store at 802EF4D8 faults before insertion. The 25 active actors stay linked. |
| 2 | Allow low writes | At 802EF574 the active list retains its first four actors. The remaining 21 are linked from address zero. No slot returned to the free list. |
| 1 | Run only 11, explicitly remove its actor through 80024B00 | Slot 6 gets the very same address. Player +648 and +714 still hold it as the actor changes to pickup bank 30. |
| 0 | Run 11 or 16 in isolation with writable low memory | Both return normally in this model, 4002 and 4001 respectively. Each leaves all 23 previous actors linked from address zero and the active head empty. |

The normal 11 selector was C4. The full-handle result follows
[the existing exhaustion path](../10/omega10-stages.md).
It does not take the negative-result exit. The interpreter sees an
initial one at 8009F744. Its first command 16 clears it and publishes
+650. The repeated step uses the same companion. This extends the
previous single-pop tests with a real palette acquisition and a
subsequent consumer. No successful pop is evidence of durable ownership.

The difference between the two empty-list outcomes follows from the
ordered insertion loop. On writable memory the zero actor receives
the former successor in its first word and the predecessor's link is
replaced with zero. A nonempty prefix can survive. Checking only
the return, first store or free count misses the lost suffix.
Neither low-page model establishes hardware disposition. The forced
reservations and release establish no stock route to exhaustion or
stale links. A capacity argument would need all the omitted owners,
their overlapping lifetimes and actual scene transitions.

## Decision on prior exact trials

Rechecked the [animation](../13/omega13-animation.md) and
[stage](../13/omega13-stages.md) workbench commands on Atlas.
The four excluded bodies remain exact in isolation.

| Scope and start | Bytes | Remaining condition |
| --- | ---: | --- |
| global 800304C0 | 2,520 | Commands 11 and 16 need valid follow-on actor and list operations, including the player companion dereferences. |
| Earth 802EF3F0 | 2,036 | A nonzero actor must survive through insertion and later use. |
| Earth 802ED05C and 802ED364 | 776 and 1,088 | The failed child selector still feeds two resource reads. The returned IDs then index shared tables. |

For both monks, include target_access.h in a local copy and replace
only the exit arguments with `TARGET_AT(short, CHILD, 0x9C)` and
`TARGET_AT(u16, CHILD, 0x9E) + 128`. Use the same earth_monk.ld.
The volatile trials grow to 780 and 1,092 bytes, three aligned edits
each. At 802ED2FC and 802ED73C the single signed load becomes an unsigned
load with a shift pair straddling the call. Neither this mismatch nor
the validity of arbitrary IDs can be waived by the delay-slot **store**
exception. Retain the original assembly for all four bodies.

The partner reload probes also still pass 8 + 8 cases for 80044CB4
and 10 for 80047E10. The link is read again after the wait. Fresh
validity remains necessary. Run `python3 tools/run_trace.py partner_reload "$ROM"`
and `python3 tools/run_trace.py stage_actor_holds "$ROM"` for those
controls and the failed-selector slices.
