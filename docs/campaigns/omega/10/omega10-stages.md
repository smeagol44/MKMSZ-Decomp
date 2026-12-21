# Omega X stage evidence

## Four independent boundaries

The pre-campaign census at `ccd6925` gives four closed, unshared
`after_return` ranges. None has an external transfer into its interior or
a second interior census root (`tools/held_boundaries.report` with those
four rows). That establishes the extent only. For independent entry
evidence we used the [cross-build criterion](../../tasks/task8c-handoff.md#evidence-standard-used)
and authenticated the SLUS-00476 USA overlay images against the checked-in
[manifest](../../../../ps1/ghidra/manifest.json). The PS1 addresses below are
scoped to their respective images. The names are descriptive.

| Bank | N64 interval, exclusive end | PS1 interval, exclusive end | N64 bytes |
|---|---|---|---:|
| Earth | 802F3F6C–802F4010 | 801383D8–8013847C | 164 |
| Earth | 802F535C–802F54D8 | 801397A8–80139930 | 380 |
| Fortress | 802EFD2C–802EFD98 | 80134274–801342EC | 108 |
| Fortress | 802EFD98–802EFDA8 | 801342EC–801342FC | 16 |

The [paired probes](../../../../tools/stage_peers.py) execute the originals from
each proposed entry, with independent endianness, globals, call targets
and controller offsets. The leaves run to return. The processes stop on
entry to the exit routine. Lookups, clones, palette calls and waits are
modeled, except for a separate real N64 palette exhaustion test. These
comparisons support bank attribution and function boundaries. They leave
the reachability of particular game states open.

### Earth

[802F3F6C](../../../../src/n64/overlays/earth/earth_slots.c) sits between the two previously matched
[floor and platform reactions](../01/omega-earth-transitions.md). PS1 Earth
has the same 0x20 frame, three-class search, mask, exit inside and
outside the loop, and unusual inherited words. Both use 0x21 + i in
the actor slot and 0xFFDCC000 at controller +714 or PS1 +414. The
probe varies the first vacant class, including none. A clone returning
zero receives no store. The related resident [slot probe](../../../../src/n64/resident/actors/slot_probe.c)
also sends the number in the actor slot to [8002F264](../../../../src/n64/resident/actors/actor_spawn.c).
That target immediately exits the current process. No live launcher
of the Earth routine is established, and we assign no spawn outcome.
The complete same-bank PS1 counterpart supplies the independent boundary.

[802F535C](../../../../src/n64/overlays/earth/earth_palette.c) lies between Earth key and type-8 award
callbacks on both ports. The N64 [reaction](../../../../src/n64/resident/unclassified/8004/segment_wp_8004e12c.c)
at 8004E12C and PS1 resident 8005870C–44 both play 0xC7 and request
a class 0x15 clone with count 3 and the current actor. PS1's entry pair
at 80058730/34 constructs 801397A8. The N64 address 802F535C is inside
the unrelated matched Wind function 802F5290. Both Earth implementations
use offsets 0x4488 and 0x450C in that order, then a three-wait cycle.
The probe checks negative, zero, one and three cycles, restored selector
and translated active value. The stage provenance of every possible
strike record in the [earlier question](../../tasks/task8c-handoff.md) is still open.

The N64 selector is signed. As in [Water](../../../../src/n64/overlays/water/water_palette.c), the
saved selector belongs to the supplied live actor and must address a
valid handle. The [handle view](../../../../src/n64/include/palette_slots.h) starts at
80290600, 128 records before 80290A00. Dynamic IDs 0x140 through 0x23F
map into the same allocation. With empty cache and all dynamic handles
busy, the final comparison at 8001C868 leaves zero in v0. The error
wrapper at 80003138 and empty 80017F68 preserve that value. The
[stock acquisition](../../../../src/n64/resident/render/resources.c) probe returns zero. The separate
zero-ID caller probe checks the resulting selector -128 against handle
zero and preserves both release calls. Neither probe establishes that
normal gameplay exhausts the cache. A literal handle base lets GCC fold
the bias and use the underlying handle array. Indexing `handles` through
the linker symbol inserts four extra words. No negative array index or
assumed negative failure sentinel is needed.

### Fortress

The [earlier hold](../07/omega7-earth.md#held--fortress-802efd2c802efd98--108-bytes)
depended on proving the active bank solely through enemy producers.
Both ports instead supply a distinct pair of adjacent leaves immediately
before the three-encounter process. The nonzero-stage resident path at
80056AF8 calls the first. PS1 8006181C calls its Fortress counterpart
after the same stage split. Each writes 128 and 64 at +570/+574 and
positions trigger 23 using the same signed shifts, bit 0x10 and ±58.
The [maintained uppercut](../02/omega2-earth.md#resident-80056780) calls the
second at 80056988. PS1 800616A0 likewise calls 801342EC, clearing one
byte. The probes cover both facings and preserve neighboring bytes.
The specific meaning of the cleared flag and non-stream actor producers
remain unresolved. The resident relocations remain neutral. The
[trigger base](../../../../src/n64/overlays/fortress/fortress_death_trigger.c) binding to v1 is
initialized. Removing it exchanges v1 and a0 over twelve words.

Wind 802F2CAC also has a PS1 counterpart between analogous neighbors at
801374E0. Both are bare returns and neither gave an independent caller
or a return contract. This remains in assembly.

### Reproduction

```sh
python3 tools/stage_peers.py "$ROM" "$PS1_ZIP"
python3 tools/trial.py "$ROM" earth_slots earth_palette fortress_death_trigger \
    earth_omega_802f3c74 earth_omega_802f4010 awards actor_spawn slot_probe \
    segment_wp_8004e12c uppercut_particles fortress_lifts fortress_encounters resources
python3 tools/register_constraints.py
```

## Earth flying monk

[802EDF50–802EECAC](../../../../src/n64/overlays/earth/earth_monk.c) implements the type-0x19 process
identified in the [registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
and [Earth catalog](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Earth.md).
[The single](../../../../src/n64/overlays/earth/earth_omega_802f029c.c) and [paired](../../../../src/n64/overlays/earth/earth_b.c)
launchers supply the variant, fixed-point origin X, pixel Y and horizontal
radius in inherited words +6F4 through +700. The process selects one of
two five-offset tables, acquires two palettes, a texture and an actor,
and unwinds earlier acquisitions on the corresponding negative or null
tests. The 20-byte sound record follows the [existing mask contract](../../tasks/task12.md).

The [contact tick](../../../../src/n64/overlays/earth/earth_wp_802ed7a4.c) restores health to 0xA6
during flight. Both it and the main process use the [same reaction
protocol](../../../../src/n64/include/earth_monk.h). Clear the old backlink when present,
pass the parent through +710, attempt a class-0x15 clone and save the
actual list successor at +70C. This can be zero or a preexisting
successor. The attack also attempts a second clone. The 18 two-tick
steps replace one flight step and only advance the animation once.
The fade loops skip the contact tick. A changed health word during or
at the end of disappearance transfers to 802EDCB8 with argument 1,
and after reappearance with argument 0. This leaves the separate
allocation questions in the reaction and death routines open.

The N64 probe in `stage_peers.py` checks three synthetic negative resource
returns and an actual empty actor pool, including release order. For
both variants it exercises both sides of the attack, real empty-pool
clone failures, the retained successor, sound record reuse, wait and
advance counts, and both death transfers. It models the player, stream,
sound, time, contact tick and successful resource calls. These tests
check branches in the original process without predicting the frequency
of any outcome in play.

The closed reachable extent ends at 802EEC78 with a back edge to
802EE218. The remaining 52 bytes before the next maintained entry
restore ra, fp and s7 through s0, unwind the 0xB0 frame and return.
The work-package tail scan found no outside reference. GCC emits the
entire range. The single 120-tick wait uses its own loop block to retain
the argument scheduling. Adding loop wrappers to the shared flight
steps changes saved-register assignment.

The apparently redundant previous-motion read has independent evidence.
N64 stores the initial value at sp+74, reloads it at 802EE6BC and
overwrites the slot at 802EE6C4. The corresponding PS1 Earth flight
loop has the same pursuit limits and XOR 1 at 8013267C–801326FC.
It initializes sp+68 at 80132538, skips the old-value load at 80132994
if motion is zero and stores the current word at 801329B0 either way.
The loaded register is overwritten before use. A conditional replacement
followed by an unconditional one preserves that shape in C. Removing
the conditional loses 12 bytes and changes the frame size. No additional
gameplay effect or original source spelling is inferred.

```sh
python3 tools/trial.py "$ROM" earth_monk earth_wp_802ed7a4 earth_omega_802f029c earth_b
python3 tools/stage_peers.py "$ROM" "$PS1_ZIP"
```

## Fire geometry processes withheld

The two local trials at 802EDCE0 and 802EE210 reproduced 1,328 and
316 bytes. **Both stay in assembly.** The 49-node bound below assumes
a pool partition that an earlier menu interaction can invalidate.
The [isolation probe](omega10-isolation.md) strands a prior list under
synthetic input timing. Even a complete clear can reclaim only reachable
nodes. There is no unconditional lower bound of 49 after such a quit.
Fire needs either a proof that the timing cannot occur or a smaller
necessary population bound with evidence for all remaining routes.
[Fire setup](../01/omega-fire-setup.md) registers them at 802ED328 and 802ED34C
as classes 1D and 1E hex. Both take their list table from controller
+6F4. The [stock triples](../02/omega2-motion-inputs.md) at 802F1738 and
802F1768 select three and one [geometry processes](../../../../src/n64/resident/render/geometry_motion.c).
The first three floor lists start with 11, 24 and 30, all within the
36 floors. The last list starts with −1 and never enters the camera
calculation. All four geometry processes run indefinitely, read their
lists from the cloned words and update the geometry from their coordinates.
The two parents keep the returned controller pointers on their own stacks.
The affected motion children write the Y word at +6F8. They leave the
+704 floor list intact.

The [three switch handlers](../../../../src/n64/overlays/fire/fire.c) set the request words.
The third also restarts the second platform, then launches a camera
hold with offsets −0x6000 and −0xA000. It waits only on its own
completion word. Keep the two sound setups on the same [20-byte
record](../07/omega7-effects.md). The [trigger event](../../../../src/n64/overlays/fire/fire_event.c)
sets 802F191C when the three awards equal 7. The second process then
requests slot 0x3C, passes its geometry controller to [8003ABF8](../../../../src/n64/resident/unclassified/8003/segment_wp_8003abf8.c)
with both bounds −640 and step 6, and exits. It does not check the
later motion launch. No new checks or retries have been introduced.

### What 49 reachable controllers suffice for

The [old hold](../01/omega.md) concerns the potential forwarding of a null
target through +6F4. This is a startup bound for the stock normal Fire
route. It depends on a valid, non-isolated scheduler list at stage
dispatch and ordinary elapsed ticks, under which a newly cloned
one-tick process runs on this pass. The underlying [pool and clone
contracts](../../tasks/task13.md) are unchanged.

* [Stage dispatch](../../../../src/n64/resident/world/stage_dispatch.c) removes every other process
  at 800160AC. [Removal](../../../../src/n64/resident/mixed/controller.c) returns each node to the
  free head. The dispatcher creates the optional 80016768, then the
  Fire loader and exits. The later clone comes first in list order.
  If [the menu](../../../../src/n64/resident/ui/menu_dispatch.c) runs, its only return performs
  another complete clear at 800799A4. Prior gameplay occupancy cannot
  be carried through either clear. The [page sequence](../../../../src/n64/resident/ui/page_sequence.c)
  rejoins before returning. Inventory rejoins at 80073BC8 before the
  follow-up clones at 80073BEC onward. A quit while isolated can instead
  reach the main menu with a reduced pool.
* The [loader](../../../../src/n64/resident/world/stage_start.c) waits 64 ticks after creating
  [the panel](../../../../src/n64/resident/world/stage_loading_panel.c), which creates no children.
  [80016768](../../../../src/n64/resident/world/process_panels.c) waits 20 then 120 before any
  further launch. With the panel retained and optional process enabled
  there are three live nodes on loader wake. Input can queue another
  sixteen per pass. The loop at 800130F8–800131A4 inserts these at
  the head, ahead of the loader. The load modes 6 or 1 prevent
  [pause, inventory](../../../../src/n64/resident/runtime/segment_wp_80014fc0.c) and stage restart
  and force the [history gate](../../../../src/n64/resident/world/process_panels.c) to exit.
  Stage enable 80017024 sets mode 7 and waits before setting 2. There
  is no new queue drain inside dispatch.
* From loader wake to its exit, one player, two layer processes, one
  texture group, three moving records, eighteen other Fire launches
  and seven resident launches add 32. File 38 contains ten frames in
  one slot. File 3A contains 56 walls, 36 floors and three moving
  records. [Setup](../../../../src/n64/overlays/fire/fire_omega_802ece30.c) and [the parser](../../../../src/n64/resident/render/scene_parser.c)
  give the count on both fresh and reused banks. The loader exits,
  leaving at most 34.
* Newest runs first. The seven resident children do not clone before
  their first waits or exits. In particular 80071500 waits even if
  its initial countdown is zero. The Fire callbacks from class 26
  down to 1F hex run next. The trigger scan waits before touching events.
  The repeating particle burst needs nine active passes. The two
  class-2 contact paths have no such controller yet. There is no
  ordinary enemy command dispatch in this prefix.
* Even allowing simultaneous player contacts, [802EFB68](../../../../src/n64/overlays/fire/fire_contact.c)
  waits before a center burst. Across its three jet tests at most one
  increment can be a multiple of eight. [800627B0](../../../../src/n64/resident/unclassified/8006/segment_wp_800627b0.c)
  makes at most two effect calls, each with at most one clone. At
  802EEF98 even a first-pass collision launches 800604CC only once
  before waiting. That child receives 8 at +708. Its count adjustment
  at 80060508–534 can only reduce this bound. Its 8006085C children
  cannot clone. The actual first frame words at file 3C selector 3
  and file 87 offset F8C are 3F0 and 1218 hex, ordinary descriptors
  outside the animation command range. This adds at most eleven nodes.
* 802EE210 and 802EDCE0 then allocate four nodes, reaching at most
  **49**. Setup zeroes 802F191C and the three switch words. No switch
  runs before these initial allocations. The first geometry child
  reaches its wait without another clone. This is a sufficient bound
  under the listed assumptions. The persistent geometry processes have no
  natural exit, and the Fire path does not remove classes 32 or 28
  hex independently of stage teardown. Later motion or camera clones
  can fail. Their returns are ignored even if a busy flag remains set.

The [alternate](../../../../src/n64/resident/unclassified/8006/segment_wp_80065428.c) and [debug](../../../../src/n64/resident/unclassified/8006/debug_opponent.c)
routes set 800C2564 and pass one triple at 800A43EC. They skip every
camera and switch access. With no free slot for geometry, the immediate
motion clone must also fail, as [tested separately](../07/omega7-effects.md).
The neutral resident symbol remains intact, as for the adjacent trigger
scan.

[The stock scheduler probe](../../../../tools/traces/stages/trace_fire_geometry.py) runs init,
the initial clear, the input drain, dispatches, context switches,
the regular loader and both geometry launchers. It checks fresh and
retry paths with up to 63 already allocated nodes, every input index
and a queue full of Start presses. Synthetic simultaneous hits force
the two effects and nine related processes. The list has 38 nodes
without contacts and 49 with them, including the retained loading
panel. The 49-node case also passes with a deliberately shortened
free list. That case runs all 64 ticks of the loader wait, draining
sixteen inputs per tick with no retained input processes. Sixteen
trigger checks exercise zero through three spare slots, including a
successful camera launch followed by a failed motion launch.
The script models I/O, display, arena, bounds, sound and timing,
accelerating the loader wait in the other four cases.
These tests cover the startup reasoning, excluding corrupted lists,
timer overflow, gameplay peaks or a proof of later 802EEF98 safety.

Both ranges are closed and unshared at intake. After back edges to
802EDE0C and 802EE2BC, the 36-byte epilogues at 802EE1EC and 802EE328
restore ra and s4 through s0 and undo the same 0x48 frame. The tail
scanner's one apparent reference to 802EE200 combines 8003DD38 with
8003DD5C across two overwrites of v0. [8003DD4C](../../../../src/n64/resident/combat/rising_strike.c)
loads the actor Y word and the latter instruction subtracts 0x1E00.
Neither addresses the tail. Removing the tied cursor adds two words
in each function. Unbinding a3 changes 38 words at the three camera
sites. These constraints belong only to the two excluded trials.

```sh
python3 tools/run_trace.py fire_geometry "$ROM"
python3 tools/run_trace.py geometry_sound "$ROM"
python3 tools/trial.py "$ROM" fire_omega_802ece30 fire_camera fire_event fire \
    geometry_height geometry_motion segment_wp_8003abf8 segment_wp_80065428 debug_opponent \
    stage_start stage_dispatch controller rising_strike
python3 tools/register_constraints.py
```

## Open Earth successor contract

Keep 802EDCB8 (664 bytes) in assembly. At 802EDE1C the stock store
sets **the list successor's** wait to 12. Across 802EDD9C–802EDE1C
there is no yield. For a well-formed list the base can be zero only
if the monk is last, no free record remains for 802EDC34, and no
class 55 hex exists anywhere to recycle. A failed final clone alone
does not establish this.

The same [stage probe](../../../../tools/stage_peers.py) runs from 802EDCB8
using the actual file 24 variant-1 streams, animation VM, clone and
masked removal. It models sound and records waits without dispatching
other processes. The 30 waits include 24 at delay two and six at one.
With one through four free records, the delay reaches 802EDB14,
802EDBB0, 802EDC34 and 802ECFE4 respectively. With none, a prior
class 55 is recycled or an existing class 15 successor is delayed.
With neither, the probe stops **before** the store with a zero base.

[Both](../../../../src/n64/overlays/earth/earth_b.c) [launchers](../../../../src/n64/overlays/earth/earth_omega_802f029c.c)
place two 80039564 processes after the new monk by reverse insertion.
They initially have to succeed for that monk to exist. The countdown
at 8003A284 is finite even with the starting value 7FF0FFFF hex.
The probe checks the decrement and timeout exit separately. The
single-monk route via player action 802F2F94 therefore still needs
a later occupancy or list-order invariant. No stock exhaustion or
actual null store is claimed.
