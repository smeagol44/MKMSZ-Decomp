# Omega XI · Actor ownership and controller classes

## The missing third occupant

Global [80063080–80063388](../../../../src/n64/resident/actors/moving_slots.c) adds 776 matching
bytes. The name describes the operation. Neither the static scan nor the
paired builds establish a live launch in the original game.

[Omega VII](../07/omega7-loops.md) identified the independent PS1 boundary at
SLUS-00476 800814FC–800817E0. Both versions read the index from a
controller (+714 on N64 and +414 on PS1), set a global, poll at 30 ticks
and test bits 0x8000 on the controller and 0x2000 on a 184-byte record.
PS1 8008163C conditionally selects s4 and 80081654 loads its actor at
+3E0 before two removals. N64 800631CC selects s4. The loads at
800631D0 and 800631FC use +6E0. Both
have two clone paths with a 60-tick wait. N64 jumps back at 80063358.
The ten detached epilogue words match the 0x30 frame, including its
single return. No other owner intersected the body in the intake census.
The reference scan excludes this body's own words and finds no external
transfer, address construction or pointer to the interval.

### Why this can match with the incoming register intact

The removal path needs **three concurrent classes**, 2, 3 and 4,
as seen from the polling process. [The audit](../../../../tools/traces/actors/trace_moving_slots.py)
traces a0 backwards through direct predecessors, including branch delays.
Of 732 direct clone calls in mapped code, 719 have immediate classes,
none 4 or 0x73. The allocator reference scan agrees on the count.
The other 13 sites have the following bounds.

| Scope and call | Class source |
|---|---|
| Global 8000B970 | [Kind 29 companion](../../../../src/n64/resident/ai/segment_wp_8000b8a0.c) tries 2 and 3 |
| Global 8001318C | [Frame actions](../../../../src/n64/resident/runtime/frame_loop.c) with nonzero entries in the 64-row table use 0x300 or 0x301 |
| Global 800367E8 and 80065B7C, Water 802ED3D4, Bridge 802ED2E0, Wind 802ED248, Fire 802ED114 | Table C index plus 0x180. At most eight records per stock [geometry file](../../../../tools/traces/stages/trace_rope_contact.py) |
| Global 80071AD4 | [Spawn limit](../10/omega10-scene.md) starts at two and the four observed writes choose one or two. 0x71 and 0x72 become 2 and 3 at 80071B68 |
| Global 80063288, 80063348, 800634D8, Earth 802F3FD0 | All four install [8002F264](../../../../src/n64/resident/actors/actor_spawn.c). Only 80063348 and [Earth](../../../../src/n64/overlays/earth/earth_slots.c) can choose 4 |

The other observed halfword stores at +6D8 temporarily select 1 or 2
and restore the old class during player construction, or write 0x15,
0x12 or 0x57. The latter includes Fortress 802ED76C in its own bank.
[General fighter normalization](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md)
allows 0x73 to become class 4. The launch limit is the key distinction.

A successful class-4 request inserts a numeric actor word 0x23 immediately
after the current controller. Earth exits immediately and resumes the
predecessor scan. This poll waits 60 immediately. Both leave the new
child next. During normal dispatch its one-tick wait expires on that
pass. The [child](../../../../src/n64/resident/actors/actor_spawn.c) saves the stream and calls
[exit](../../../../src/n64/resident/mixed/controller.c) at 8002F28C, before actor construction or a
wait. Exit transfers to the scheduler or spins if unlinked. No other
process can observe this placeholder at a later poll under that order.
A failed request adds nothing. Thus the identified launch paths cannot
supply a persistent third occupant, even if a caller of the poll turns up.

This argument assumes ordinary normal-mode dispatch, a valid Table C
index and intact engine state. It excludes unknown computed entry paths,
corruption, arbitrary class injection and a stall long enough to wrap the
signed wait. The probe uses the real context transfers and the empty interrupt wrappers
from this build. With synthetic extra ticks 32768 the child still exits. At 32769
its wait becomes 32767. A new persistent class-4 producer would reopen the
analysis.

### What the withheld path actually does

A synthetic persistent third class permits removal. With no inhibit flag,
the greatest positive signed horizontal magnitude wins, with an earlier
class winning ties. Zero and the wrapped magnitude of 0x80000000 cannot
replace a zero maximum. In that case the stock code consumes s4 unchanged.
The empty constraint captures that register and the loop retains the last
selection. A separate barrier preserves coordinate reloads after selection.
For such injected cases the comparison requires live actors and the s4
fallback needs readable controller storage. No validity is assumed for an
arbitrary saved register. The probe varies the seed and checks both free
lists, including immediate reuse of the controller followed by child exit.

Word 801AE450 suppresses the 0x502 distance test in
[actor culling](../../../../src/n64/resident/actors/actor_culling.c). The view checks still run.
The [adjacent poll](../../../../src/n64/resident/actors/slot_probe.c) clears this word and tests only
class 2. Neither poll guarantees that an actor appears.

```sh
python3 tools/run_trace.py moving_slots "$ROM"
python3 tools/loop_contracts.py "$ROM"
python3 tools/trial.py "$ROM" moving_slots actor_spawn slot_probe earth_slots controller actor_culling character_spawn segment_wp_800719f0
```

## Effect ownership and the null actor paths

The [ownership probe](../../../../tools/traces/actors/trace_effect_ownership.py) runs stock
allocation, animation, context switching, list operations and releases
in synthetic pools. It loads the authenticated Prison file 49 or Temple
file 60. No allocator or animation result is stubbed. Figures below count
dispatches with zero extra ticks. Neither fixture is a game boot.

### The actor pool

[80024520](../../../../src/n64/resident/actors/segment_wp_80024520.c), called by the
[scene reset](../../../../src/n64/resident/ai/control_actions.c), writes 79 links from 8010BD20
and a terminal null at 80111388. The resulting 80 actors have stride
0x118. Reset clears the active head. It can reclaim every slot without
walking the controllers or clearing an actor's payload. The probe forces
reset while an owner still points to its actor. Its X coordinate and
back pointer survive until [800245A4](../../../../src/n64/resident/mixed/actors.c) reuses the slot.
Thus capacity after reset says nothing about the validity of an old
controller reference. This test deliberately violates the usual
transition order.

### The constructor

Global 8005EF5C has 41 direct calls. Its six inputs are the resource
selector, palette data base, X, Y, layer and flip request bits. The
observable result for callers is current controller +6E0. It reads
that same word to choose between two constructors. The controller's
actor must be null for a new group, or a live template in the group
whose owner is still published at 800B8D1C. No yield separates the
requests in the [Temple group](../../../../src/n64/overlays/temple/temple_wp_802f0918.c).

| Input and pressure | Stock result |
|---|---|
| Empty +6E0, dynamic palettes all busy | With the seeded empty cache, 8001C868 leaves zero in v0 through the [empty error path](../10/omega10-stages.md). 8005EFC8 accepts that result and stores selector -128. The earlier negative [Prison injection](../10/omega10-prison.md) tests a branch, not this exhaustion result. |
| Empty +6E0, insufficient texture space | Releases the palette and returns with +6E0 zero |
| Empty +6E0, no free actor | [800281A0](../../../../src/n64/resident/mixed/actors.c) publishes zero. The constructor releases palette and texture. |
| Empty +6E0, no free controller | Removes the actor and clears +6E0. The palette reference and texture remain busy. 8005F2E8 jumps with a store of 1 at zero +708 in its delay slot. The probe stops before the jump. |
| Live template, no free actor | Clears +6E0 and returns. The prior owner and its handles remain live. |
| Live template, no free controller | Removes the duplicate, clears +6E0 and returns without touching the owner's handles or the +708 latch |

The two clone failures differ even though both unlink an actor. A live
template copies +4 through +117 before applying new coordinates, layer
and effects flags. The source's +4 owner and +7C pointer into its inline
bounds survive. The duplicate child takes its owner through controller
+714, copied from 800B8D1C. The original group's global pointer remains
after exit and can designate reused controller storage. A previous
successful request alone cannot authenticate it.

### Two schedulable orders

The [owner](../../../../src/n64/resident/mixed/process_launch.c) sets +708 before playing the phase,
unlinks its actor, releases both handles, clears +708 and waits six ticks
before exiting. The creator pre-sets the latch so a [follower](../../../../src/n64/resident/actors/segment_wp_8005ee94.c)
can run first. While set, the follower copies precisely +60 through +9F,
clears +FA and waits four ticks. It holds no additional palette reference
and removes only its own actor when the latch clears.

* File 49 selector 3 has seven frames. Owner release occurs at dispatch
  29 and owner exit at 35. With the ordinary newest-first list, the
  follower sees the previous descriptor. It remains linked until 33,
  with a bounds pointer into the already reusable first actor. The probe
  reallocates that slot during this interval. Reversing the two controllers
  via 800287C8 makes the follower see each new descriptor and unlink on
  dispatch 29.
* Temple 802EFCC4 calls 802F0918 with a region index. With sufficient
  capacity the latter requests an owner and four duplicates and swaps
  the newest child with the first one. The measured X order is region
  X plus -128, -64, 0, 64 and 128 world units. One texture and one
  palette reference support all five actors. With file 60 the group
  releases at dispatch 53 and the remaining controller exits at 59.

This explains the ordering in the [resident fall](../../../../src/n64/resident/world/player_fall.c)
and Temple bursts. The observed reuse window does not establish a visible
artifact. There is no bound yet on coincident effects and other occupants
at all 41 call sites. Keep the constructor in assembly. [Bridge 802F0D08](../../../../src/n64/overlays/bridge/bridge_wp_802f0d08.c)
tests +6E0 before setting velocities. The resident 8006D004 and 8006D388
paths at 8006D1D0 and 8006D4C4 instead need positive resource bounds
as well as a controller at the original request.

```sh
python3 tools/run_trace.py effect_ownership "$ROM"
python3 tools/run_trace.py prison_intro "$ROM"
python3 tools/trial.py "$ROM" process_launch segment_wp_80024520 control_actions segment_wp_8005ee94 temple_wp_802f0918 temple_b
```

## Earth rope replacement under the scheduler

[Omega X](../10/omega10-combat.md#earth-lift-replacement-needs-another-actor)
stopped before dispatching the sibling. [The new fixture](../../../../tools/traces/stages/trace_earth_rope.py)
runs [Earth setup](../../../../src/n64/overlays/earth/earth_omega_802efbe4.c) and the resulting
controller list, including the pickup manager, both ropes and the lifts.
It loads stock files 9C, 30, 31, 33, 35 and 87. Selector 4 also uses the
second mesh and encounter files 50–53. The regular scheduler runs with
zero extra ticks. The player stands at the selector placement with
synthetic bounds and inputs. Background actors, player control, HUD,
enemy commands, audio and the main display loop are outside this test.
The scene linker skips a palette edit. A headroom test holds allocated
actors off-list, then runs the next dispatch.

### First dispatch and replacement

The [last animated texture group](../../../../src/n64/resident/render/texture_groups.c) in file 33
leaves its frame count, **7**, in controller +6E0. Cloning copies that
word. Neither the initial rope controllers nor the replacement publish
their actors there. A nonzero +6E0 is insufficient evidence of ownership.
At setup the pickup manager takes 23 actors for difficulty zero or 20
for positive difficulty with untouched records. The two ropes then take
one each, class 0x181 before 0x180. Selector 4 adds an intervening request
from the [encounter gate](../../../../src/n64/overlays/earth/earth_encounter_gate.c).

The [first lift](../../../../src/n64/overlays/earth/earth_first_lift.c) removes class 0x180 and
replaces it in the same controller slot. At selectors 1–2 the test
forces contact and award bit 0 after the first scan, bypassing lift
travel. At selectors 3–8 the normal four-tick wait expires on scan 5.
In both paths the [later lift](../../../../src/n64/overlays/earth/earth_omega_802f1368.c) runs
before the replacement. These are the **additional** actor costs in
that dispatch, assuming successful controller requests.

| Earth setup | Extra actors | First failure under synthetic pressure |
|---|---:|---|
| 1–4, or 5–8 with 802F5520 set | 1 | With zero free, 800246A4 would read the layer through null |
| 5–8 with 802F5520 clear | 2 | With zero free, 802EF4D8 would store to null +9C. With one free, 800246A4 would read through null. |

The full selector sweep uses difficulty 2 and a clear flag. Separate
tests vary pressure on selectors 1, 3, 5 and 6 and the flag on 6.
No claim that every combination can occur in play follows from this
matrix. The probe stops before each invalid access.

Each successful replacement leaves **three strip actors** on the active
list and three references to the palette sourced from 800B18B0. On
one call to [80017F80](../../../../src/n64/resident/render/actor_update.c), the [strip draw
entry](../../../../src/n64/resident/render/actor_strip.c) receives three different actors with
+98 pointers 801115E8, 80111530 and 80111530. Both old and new actors
use the same mutable record. Strip drawing and final display submission
are intercepted, so the test establishes dispatch order only. There is
no conclusion about visible doubling. The remaining 80036964 hold
needs worst-case occupancy, including the other launch sites and live
overlap during actual lift travel.

### Earth file 30 slot 6

The canonical [Earth catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Earth.md)
lists slot 6 as an unknown non-pickup resource at offset 1088.
Earth 802EF3F0 passes file 30 +18 to [800281A0](../../../../src/n64/resident/mixed/actors.c) at
802EF4C4, inserts the result and clones [802EF344](../../../../src/n64/overlays/earth/earth_wp_802ef344.c)
at 802EF5A0. This accounts for the additional actor at selector 4
and the second request in the table. The [index 1 award](../../../../src/n64/multi_scope/awards.c)
sets 802F5520. This flag suppresses the later lift's slot 6 launch and
can also end a running instance.

The child receives the shared actor in +6E0. It adjusts vertical
velocity at +18 by the step at +10 every two ticks and reverses that
step on reaching either endpoint. A synthetic isolation of this child
checks all 80 ticks of a full period. After rejoining the list, the
fixture forces 802F5520 on the selector 5 route. On dispatch 130 after
that change, 802EF870 removes the actor. The parent reads the texture
and palette selectors from the now free actor and calls both release
functions before removing the child at 802EF8B4. [Omega XIII](../13/omega13-stages.md#slot-6-releases)
checks the resulting state. Only the texture becomes free in this fixture. There is no yield or intervening
allocation in that sequence. Reordering teardown to clear the payload
at release would lose these handle values.

```sh
python3 tools/run_trace.py earth_rope "$ROM"
python3 tools/run_trace.py rope_replacement "$ROM"
python3 tools/trial.py "$ROM" earth_wp_802ef344 earth_first_lift earth_omega_802f1368 earth_omega_802efbe4
```
