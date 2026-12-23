# Omega XIII · Contact effects and ownership

[The Omega XI hold](../11/omega11-process.md#global-800604cc-remains-an-isolated-trial)
concerned a store after an unchecked clone. [The new body](../../../../src/n64/resident/actors/contact_burst.c)
retains it under the [site review rule](../12/omega12-low-access.md). No global
capacity assumption is needed. The independently assigned name is
`spawn_contact_burst`, global 800604CC–8006085C exclusive (912 bytes).
The preceding splash ends there, the following child is a separate
clone entry and the burst returns through its own epilogue. Four volatile
locals retain the compiler's endpoint spills. The original trial remains
reproducible with its address alias.

## Which record is inherited?

The [launcher survey](../../../../tools/traces/actors/trace_burst_contracts.py) still finds 20
scoped calls. This count comes from specific address constructions, so
it need not be exhaustive. For example:

- [8004F034](../../../../src/n64/resident/combat/hit_reactions.c) clips a quarter from either vertical
  end of the player bounds and asks for eight particles. [8004F280](../../../../src/n64/resident/combat/launch_hit_reactions.c)
  uses full bounds of the current actor and requests fifteen on stage 8.
  Other stages pass a different argument layout to 8005ED88.
- [Bridge](../../../../src/n64/overlays/bridge/bridge_zones.c) writes the **controller address** into
  the first child's +6E0. Its second request supplies an actor. In the
  [Prison](../../../../src/n64/overlays/prison/prison_crusher.c) and [Temple](../../../../src/n64/overlays/temple/temple_crushing_column.c) scans a
  caller can remove the actor before dispatch. A slot can have stale or
  replacement contents. The burst samples only an aligned halfword at
  +78 of a nonzero incoming record, before requesting an actor of its own.
  Values 0xE, 0xF and 0x14–0x18 select 800B1994. Otherwise it uses 800B1950.
  There is no basis for interpreting the controller's stack bytes as a
  live actor tag. The sampler is target-specific.
- [Uppercut](../../../../src/n64/resident/combat/uppercut_particles.c) starts
  [800566AC](../../../../src/n64/resident/actors/uppercut_bursts.c). Its repeated endpoints put
  both groups at one origin with unequal X biases depending on facing.
  The second group sees 800A1614 set to 0x10 before the launcher resets
  the global. Both groups can outlive the launcher.

## The successor store and later ownership

In the pinned build the call at 80060788 can return zero. The subsequent
loads take the current controller and its **actual next link**. At
800607A0 a word store writes the current address to successor +6F4.
This is an ordinary instruction outside a delay slot. The volatile target
expression models that attempt, including unsigned addition from a zero
base. An old successor can be unrelated. If there is no successor, only
a writable synthetic page allows the low store in this probe. A protected
page faults at that PC, with the actor already inserted, both handles held
and no new count published. This establishes neither N64 translation nor
gameplay reachability. There is no further dereference of the failed
result. The owner publishes the attempt count to its own +680, sleeps
one tick, then alternates three-tick waits and advances of its own source
until the count clears. It never tests the allocator result to award credit.

[The new replay](../../../../tools/traces/actors/trace_burst_lifetime.py) uses XI's seeded pools,
the 8004F0B4 player launch slice, a synthetic subject, file 87, the stock
scheduler, palette, texture, animation, actor and controller code. Other
processes sleep. Dispatch numbers start at zero and are not video frames.

- With 64 live controllers and two free actors, the one child finishes
  on pass 48. The owner removes the source on 49 and releases the two
  handles on 51. If only the source fits, the child exits without a
  decrement. At 65 live, a writable successor store also leaves one
  outstanding. Both failures still hold the source and handles on pass
  64. The test repeats with 32 parked controllers included in the count.
- Removing a sleeping child bypasses its actor cleanup and debit. Removing
  the owner and immediately reusing its slot for a sleeping process leaves
  the source linked. The child debits the replacement's seeded counter
  from seven to six on pass 48. The pointer records an address without a
  generation check. These are deliberate interventions, with no identified
  ordinary route to these schedules.
- An early texture failure drops the palette immediately. A failed source
  allocation still waits two ticks before releasing both handles.
- With the launcher entry substituted and both facing inputs tested,
  two groups of six actors expose render words 0x1040 and 0x1050 on pass
  four. The palette has two references. Both sources have disappeared by
  pass 51 but the second reference persists until pass 53. Actor removal
  and handle release are distinct events.

Recheck with the private image and [target access suite](../12/omega12-low-access.md#recheck-every-admitted-unit).

```sh
python3 tools/run_trace.py burst_contracts "$ROM"
python3 tools/run_trace.py burst_lifetime "$ROM"
python3 tools/trial.py "$ROM" contact_burst segment_wp_8006085c segment_wp_800566ac uppercut_particles hit_reactions segment_wp_8004f280 bridge_frame_hazards bridge_zones contact_reactions earth_crush earth_floor_drop earth_platform prison_crusher temple_crushing_column wind_stage_events
```

## From partner handoff to projectile and model

[Four more processes](../../../../src/n64/resident/actors/impact_projectiles.c) add 2,736 bytes.
All use the per-kind table at 800AF340 identified in the
[Wiki](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md).
Their arguments to 8002BA04 select records by word index. A low-half
result of 0x8000 takes the contact branch. This supplies no proof of
the collision implementation. The model path extends the
[previous XZ and XY tests](../12/omega12-models.md).

| Entry and strike index | Request PC | X, Y, Z store PCs | Following call with Z in its slot |
|---|---|---|---|
| 80045774, 19 | 80045968 | 8004598C, 80045990, 80045998 | 80030378 |
| 80045C10, 20 then 21 then 22 | 80045CF0 | 80045D1C, 80045D20, 80045D28 | 80064FA4 |
| 800476C0, 16 | 800478B0 | 800478D0, 800478D4, 800478DC | 80064FA4 |
| 80048228, 12 | 8004848C | 800484B8, 800484BC, 800484C4 | 8002830C |

At each site the class 0x100 clone result supplies the base. The parent
reloads all three words from 80111DB8, 802E7E08 and 802C0FA4 before
writing offsets +6F4, +6F8 and +6FC. Interleaving each load with a
volatile store disturbed this schedule. Keeping separate local snapshots
preserved it. Only the last store uses the delay-slot spelling. No
subsequent parent operation reads through the result. In particular
the second clone at 800484C0 takes its arguments from the current
controller independently of the preceding clone result.

[The probe](../../../../tools/traces/combat/trace_projectile_transfer.py) runs each issuing
process through texture release, actor removal and controller exit on
success and with an empty free list and writable low page. With a
protected page and no spare slot, each first word store faults before
those releases. The cases check instruction, base, width, value and order
in both facing directions. Healthy cases deny guest data access to the
entire low page. The tests use file 93 with kind 27 and file 96 with
kind 29, synthetic stage and actor state, and a supplied floor record.
They substitute audio, contact and view-exit results. The scheduler,
attachment and projectile constructors, animations, floor search, child
models and resource calls are original. There is no world integration
or hardware reachability claim.

- **Transfer.** 80045BC8–80045BD0 loads the address 80045774 into a1
  for 80032CD4. This is an entry even without a direct call or a clone
  to that address. The replay runs 80045A0C from entry. The first child
  (800456C8) publishes the new actor to owner +648 and stores the
  controller and texture in actor +04 and +102. After seven paired steps,
  the owner clears +648 and restarts the child instead of freeing it.
  The restarted process uses the surviving texture after unlinking its
  actor, with no intervening allocation. In the fixture that handoff is
  on pass 30. The new child entry is independently bounded by the
  preceding constructor return and the next called entry 80045A0C.
  80045A0C itself still needs the child publication after a wait, like
  [the two Omega XII holds](../12/omega12-contacts.md). On a forced controller,
  actor **or** texture shortage, +648 remains zero. Protecting the low
  page after pass zero gives a read fault at 80045ABC on pass two for
  all three. In a separate writable control, place zero at 04 and 6E0
  and a valid resource base at 98. Selection via a zero current
  controller writes the phase cursor at 6E4. The later paired update
  reaches 80044B7C with a zero current controller again. These are
  constructed memory contents, not a player reproduction.
- **Timing.** The other entries are process requests at 80045EC0,
  80047A58 and 800485AC, ending at the separately matched launchers
  80045E88, 8004796C and 8004851C. On forty forced misses 80045C10
  checks indices 20, 21 and then 22 thirty-eight times. On a hit it
  aligns player X and advances for another 52 ticks. The descending
  projectile uses 8004B71C with width 48. A miss still reads a word at
  table minus 0xB4 at 80047734. With an earlier synthetic word of
  0x300 it can finish on the next pass. Blocking that page faults before
  construction. [Omega II](../02/omega2-combat.md#shinnok-action-loop) explains
  possible real locations of this word for the related 80048D90.
- **Two kinds of reuse.** 80048228 asks for the color process first and
  the trail second. Insertion at the head of the suffix reverses their
  order. With a first-test hit the projectile releases its texture and
  actor, then exits on pass 13. Still on pass 13, 8004817C inherits the
  returned actor and reads its kind, position and facing before its own
  allocation clears and reuses that slot. The color process starts
  80060E68 on the projectile's former **controller** slot. Its projected
  Y comes from the selected floor. A tick later 80061220 gets the
  original Y. Three misses before a hit instead produce an additional
  trail with a separate actor on pass 15.
- **Constructor choice.** The [two shared declarations](../../../../src/n64/include/effect_spawn.h)
  now cover every maintained caller. The register at 80046F84 is used
  full-width at 80046FB8, even when a caller starts with a halfword.
  Eight probes give the same actor a different controller snapshot.
  `spawn_effect_from_actor` uses the slot coordinates, while
  `spawn_effect_from_args` uses the snapshot, including zero Z becoming
  0xFFFFFFFF. Both inherit facing. Either zero dimension leaves the
  output untouched and selects 0x23. See [Ice Clone](omega13-ice.md)
  for actual reuse of the source actor before a later call.
- **Reference ownership.** In 80047160 → 80046F74 the palette is
  acquired before the actor. With kind 29 and file 96, both actor
  exhaustion and a negative texture result leave one cache reference
  at source base +2E670. The former clears +6E0. The latter returns
  the actor with temporary slot 0x23 while the retired controller's
  +6E0 still points there. A busy palette pool instead supplies zero
  and the actor carries selector 0xFF80. Successful trail construction
  increases that source's cache reference count again. The tested
  processes release textures and actors without balancing these
  references. This does not prove persistence across a cache reset.

```sh
python3 tools/trial.py "$ROM" impact_projectiles actor_effects effect_actions segment_wp_8004b71c segment_wp_80044964 model_effects
python3 tools/run_trace.py projectile_transfer "$ROM"
```

## A floor query shared by drawing, combat and model effects

8004B71C is now `find_floor_by_span`. The caller declarations share the
[32-bit result and floor view](../../../../src/n64/include/floor_search.h), including the
stage-9 reflected-actor branch which still keeps its local index narrow.
A signed halfword index is sign-extended to the full return register.
See [Omega II](../02/omega2-combat.md#shinnok-action-loop) and the
[Wiki's table F](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md#stock-floor-regions).

This query differs from movement-floor selection. It spans X minus and
plus arithmetic half-width. Equality at either endpoint passes. It
requires an enabled row with base Y at or below the given Y in a
downward-positive system. The smallest qualifying Y wins, with ties
going to the earlier row. There is no Z comparison and intermediate
points do not shape this height. The array view spans the storage
available in one row, without assuming every eight-byte group is a
point. Only two to four points occur in the original packages tested.
The word at +94 can carry unrelated flags.

[The search replay](../../../../tools/traces/stages/trace_floor_search.py) compares all 325
floor rows in twelve original geometry packages, with all records
enabled synthetically. Four queries per row exercise both edges,
a width of two and a width of 48. Five additional synthetic tests
cover ties, odd widths, filtering and misses. The tests say nothing
about which records are enabled at runtime.

The projection helper at 80044964, Earth crush debris, ice flight and
the reflected-actor branch each test for -1. Four more callers join
800476C0 in consuming the preceding Y word unconditionally. These
existing matches now use unsigned address formation and a volatile
load. Their probes run from entry to the instruction after the read
with a second-row hit, readable preceding word and protected preceding
page. Each width, effective address, loaded value or fault PC is checked.

| Entry | Load | Later use |
|---|---|---|
| 80048D90 | 80048E14 | Shinnok movement height |
| 80057478, kind 15 decimal | 8005778C | Class 0x207 payload |
| 80059070 | 800590D0 | Biased vertical motion threshold |
| 800594A8 | 8005950C | Actor Y before tracking another actor |

These accesses do not add binary coverage. The tests establish the
word consumed on a miss. They do not validate later behavior with
arbitrary preceding memory or any other unchecked inputs.

```sh
python3 tools/run_trace.py floor_search "$ROM"
python3 tools/trial.py "$ROM" actor_update actor_effects earth_crush ice_projectile impact_projectiles segment_8005_w3 segment_wp_80044964 segment_wp_8004b71c segment_wp_80059070 segment_wp_800594a8 shinnok_actions
```

## Disarm transitions and an independent negative control

The [Wiki's armed-family transition](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md)
connects the floor query to the detached weapon process. The separate
[Omega XII tests](../12/omega12-combat-stores.md) cover 800572C4. The five
branches of [80057478](../../../../src/n64/resident/combat/recovery.c) now preserve their
own unchecked class 0x207 publication order. The obsolete private view
of controller padding is gone. This is a preservation improvement to
an existing match, with no additional bytes.

| Prior kind | New kind | Initial package slot | First store PC | Floor source and bias |
|---|---|---|---|---|
| 15 hex | 14 hex | 80112008 | 80057520 | Controller + AC00 |
| 16 hex | 14 hex | 802C0FA0 | 800575B8 | Controller + BE00 |
| 17 hex | 14 hex | 80111ED0 | 80057650 | Controller + C800 |
| 18 hex | 14 hex | 802E823C | 800576E8 | Controller + B900 |
| 0F hex | 0E hex | 802E83E4 | 80057814 | Floor search + AC00 |

The first four paths write the detached package at +684, then share
800576F0, 800576F4, 800576F8 and 80057700 to write the palette offset,
two zero words and the adjusted height. The last branch writes height
first, then palette offset, selector one, zero and package at 8005781C,
80057820, 80057824 and 80057828. These are all volatile word attempts.
No path reads the child after publication. Both animation bank and
kind have already changed at the first attempted store. The render and
reaction masks only change after the last one. Keeping the shared tail,
four local bindings and an empty scheduling barrier matches all 1,036
bytes. The barrier keeps the addition after the two zero stores.
Removing any one of the five constraints disturbed the isolated build.

[The disarm replay](../../../../tools/traces/combat/trace_disarm.py) checks each store in three
pool conditions and includes 25 no-launch controls. It also follows the
actual child through the scheduler with files 8F, 90 and 91 alongside
8E, and 23 alongside 22. The 18 hex branch uses a synthetic bank for
the parent test only. For successful controls, forcing Y to the current
floor at each of the first two waits permits both airborne phases to
finish. The second height is C800 greater. The original code releases
both handles. A negative texture result leaves the earlier palette
reference. Sound and pan are modeled.

**Global 8005E1FC remains in assembly.** With no spare actor and a
protected first page the selector clears +6E0 and the halfword store at
8005E2A0 faults at address 9C. Both handles are live. A writable
fixture with one active actor at layer -1 reaches the ordinary list
inserter with argument zero. Its store to the attempted actor link puts
the former head at guest address zero and the list head becomes zero.
The replay stops at animation entry 800304C0, still with argument zero.
Preserving the first attempted write would leave this later dependency
unresolved. The test deliberately supplies the shortage and layout. It
does not demonstrate that this can happen during play.

```sh
python3 tools/trial.py "$ROM" segment_8005_w3
python3 tools/run_trace.py disarm "$ROM"
python3 tools/register_constraints.py
```

## Floor geometry supplies the secondary sprite Y

Global 80027D50 ties together what looked like separate actor views.
The final stage contact call at 80024F08 and direct Prison calls at
802EDA70 and 802F08C0 all compute +C from actor X/Y and floor table F.
Fortress also calls it at 802F0F80. In the two secondary sprite paths
[previously traced](../02/omega2-resident.md), loads at 8001A92C and 8001AB3C
consume this signed fixed-point word. The synthetic replay passes the
same actor from the sampler to each original quad routine, stopping at
the call to 80024754. Both use the sampled Y plus the translation,
including on a miss. The inverted quad also subtracts the bottom extent,
14 pixels in this fixture. This identifies a producer without implying
that every draw is preceded by a fresh sample or that a default value
is visible.

The endpoint search and actor sampler share a row layout, but disagree
even on ordinary boundaries. On the 325 original rows, X increases
strictly within each polyline. The sampler uses half-open intervals,
taking the **right** point's signed Y offset within the interval. There
is no interpolation, enable mask, width or Z check. It chooses the
nearest height at or below the actor with a gap strictly less than
16,000 pixels. Default is 32,000 pixels. An exhausted X scan reads the
next dx beyond the counted points. All 325 rows have zero dx there and
a strictly positive last dx, so X at or beyond the last endpoint fails.
This is a property of the checked packages before any runtime editing.
The independent comparison covers 1,300 paired queries, with additional
synthetic cases including an explicitly disabled row.

## Insertion can cut a suffix

The child failure in 8005E1FC generalizes beyond effects. The ten
synthetic controls in `trace_null_insert.py` give Earth rope setup
(global 80036964, package 35) and Prison (overlay 802F0754, package 8F)
one existing actor at layer -1. Supply enough actors, force immediate
exhaustion, or exhaust after Prison's first success. With the first
page protected the first failing access is the layer read at 800246A4
for Earth or the texture store at 802F0818 for Prison. With writable
low memory the given layout makes insertion of the zero result write
the old actor to address zero and sever its incoming link. This can
leave a nonempty active list. Prison's second failure preserves the
first new actor at the head but loses the old tail. The failed path
has already stored the floor miss default at 0C and still supplies
zero at the 800304C0 call. Earth writes the rope backpointer at 98.
Thus a direct target access at the first unchecked store alone would
not establish either caller. These are bounded shortage tests, distinct
from the proven fresh [Prison intro](../10/omega10-prison.md) allocation
bound. Neither shortage has been demonstrated during play.

```sh
python3 tools/trial.py "$ROM" segment_wp_80027d50 stage_collision prison_intro
python3 tools/run_trace.py floor_search "$ROM"
python3 tools/run_trace.py null_insert "$ROM"
```
