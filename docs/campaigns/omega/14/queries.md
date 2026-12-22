# A miss can launch a hit effect

The mode bit at global 8002BA04 does not make collision read-only.
[Sigma](../../sigma/sigma.md#collision-queries-strike-contact) identified the
three decision callers. [The new probe](../../../../tools/traces/combat/trace_strike_queries.py)
runs each one through the actual wrapper and core, using a constructed
[Fire pair](../../../../tools/traces/stages/trace_fire_freeze.py). It also checks
both direct calls into 8002BADC and the mode census of 70 contact and
three query calls to 8002BA04. These counts describe direct calls only.

## Reproduce

```sh
python3 tools/run_trace.py strike_queries "$ROM" --compare
```

The private N64 image supplies both record tables, actors' resources and
code. The fixture chooses the positions, action and record index. It uses
the Fire service replacements, including a sound intercept. The stock
body and the separately linked trial run in fresh worlds. The latter
must fit the interval and preserve all 108 ordered calls. No matching
credit follows from this comparison.

## Results

80008174 selected opponent records 0, 4 and 8. At separation 5 only 8
returned 0x8000 and reached restart. At 900 all missed. 8000B34C used
record 8, reaching restart in both cases with the same near and far
query results. The probes stop before executing the restarted entry.

8000889C borrows the player as current controller and reads player
halfword +6C2. With index 19 decimal and hero kind 4 this selects
800AF634. The opponent has kind 12. At separation 5, changing the
player action from 0x1D to 0x1E changes the following observations.

| Observation | 0x1D | 0x1E |
|---|---|---|
| Query return and 80111EA6 | 0x8000 | 0x4000 |
| Class 0x28 emitter | None | One, inserted immediately after the player |
| Pending halfword 8010BCE8 | 0xFFFF | 0x145, passed to 80064C18 |
| Reciprocal links, health, action snapshot | Unchanged | Unchanged |

Both actions miss without an emitter at separation 900. All 13 setups
clear a prefilled 802ECD88. In the special case the call at 8002DC54
precedes the ordinary query exit. Its branch continues scanning and
does not increment the hit count. The wrapper subsequently requests
sound on this route. The AI restores the opponent controller and actor.
No statement here covers every encounter callback or establishes that
the AI naturally chooses this action, record and spacing together.

## Two owners after return

The new child inherits the hero actor in +6E0. The stores publish
5 at +680, the opponent controller at +684 and −0x3C00 at +688.
Park the original pair and run 13 stock dispatches with two extra ticks.
8003FDD0 takes coordinates from the actor found through +684 at entry.
Swapping that actor for the hero just before dispatch zero changes the
snapshot. Restoring it and changing the rival's X after the first pass
leaves the five snapshots unchanged within each run. The particle
entries occur on passes 0, 3, 6, 9 and 12. In both runs changing hero
facing after pass zero switches the four later render words from 0x50
to 0x40. The facing source is the inherited actor even when the position
comes from its opponent. This extends [the Ice Clone controls](../13/omega13-ice.md)
to a second producer with distinct links. The substitution is deliberate.
Neither full-system timing nor audible output was measured.
