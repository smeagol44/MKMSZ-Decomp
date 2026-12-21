# Omega X — resident reactions and effects

## Global 80053028–800532B4

[Reaction preamble](../../../../src/n64/resident/combat/reaction_preamble.c) is a descriptive name from
[the analysis registry](https://github.com/smeagol44/MKMSZ-Ghidra/blob/main/analysis/functions.tsv).
The [Fire stumble](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
is one caller. The stock census records 103 distinct direct call sites,
99 in matched bodies at intake. Existing callers retain the numeric
linker label at this same address. Four o32 words enter, with only the low
halfwords of mode and subtype used. The query at 8002B690 reads
controller +6B2, ignoring the actor still passed in a0. A linkage alias
keeps this call view separate from the no-argument definition.

- Kind 8 clears six words spaced 0x80 apart and uses sound slots 0x77
  and 0x76. Kind 0x1B uses 0x1C9. The player uses 0x4A independently.
- Modes 0 and 2 set action 0x503 and use the same callback base
  800A13A4 after different preparations. Mode 1 suppresses the airborne
  hook, increments +6CA, clears +6CC and uses 800A132C. Both tables
  initially have 30 zero words each. No population mechanism is assumed.
- For kind 0x1D and nonzero subtype the second dispatch decrements +6CC
  and calls without a null check. The words at 800A1304 and 800A1308
  lead to 800592D8 and 8005938C. Subtype 4 occurs at e.g. 80050CAC,
  but its offset overlaps the [byte flags](../../../../src/n64/resident/combat/launch_reactions.c)
  starting at 800A130C. This is a raw indexed load, with no inferred
  fourth valid callback or proof that the combination occurs.
- Only kind 0x1D with tag 0x40 skips palette reset. The final hook is
  independent of the airborne test. All four indirect edges are calls.

The linked GCC trial matched all 652 bytes and 197 existing outputs
in the 44 units referencing the old label. A local bounded MIPS check
exercised 768 combinations of modes 0–3, kinds 1/8/27/29, subtypes 0–2,
tag 1/64, +6B2 clear/set, actor callbacks absent/present and player
identity. It checked call order, the six words, +6AA, +6CA and +6CC,
with high input halfwords set and calls intercepted except 8002B690.
This checks dispatch in synthetic states, without gameplay claims.

## Allocation review

The isolated 364-byte trial at 80058A3C matches but writes +680 and +684
through an unchecked result of the class 0x100 clone. No count is credited.
The [clone-store review](../02/omega2-clone-stores.md) still applies.

## Global 8005BFB0–8005D9EC

[Gameplay HUD](../../../../src/n64/resident/ui/gameplay_hud.c) is the descriptive
[Wiki identification](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md).
Nine class 0x15 clone sites in the three stage-start units pass this
entry. It writes its own class to 0x12. The [stage comparison](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Flow-and-Selector.md)
distinguishes scheduling from visibility. No new gameplay test is claimed.

The old incoming-fp objection has a local answer. At 8005C4DC the
comparison reads fp before any assignment in this process. Its delay
slot updates the remembered health on **both** outcomes. Equality
stores 1 to sp+6C and copies sp+64 to sp+5C. On the first pass those
values already match, from 8005C2A0 and 8005C37C. At 8005C594 the
signed 8-bit shift replaces fp with the new integer Y. Subsequent
comparisons use the preceding Y. The [empty output](../../../register-constraints.md)
retains the incoming register and leaves its initial value unspecified.
Keep the ordinary local copy. Binding the entire live Y variable directly
to fp let GCC 2.7.2 overlap it with an opacity constant.

The stock bank at file 87 provides six frame headers via three byte
offsets each. The sliding frame starts eight pixels above zero.
The display waits four ticks, then sleeps two ticks per pass. Each
fifth pass increments the actual Ice meter at player +656 up to 166,
independently of visibility. The displayed Ice value follows by one.
Displayed player and opponent health fall by at most three per pass
for ordinary meter values and snap up on increases. The word at
801AE548 gates the opponent display. The first 30 signed maxima at
800A5F54 for opponent actor kinds are positive, 41 to 498. The
unmodified division assumes a valid kind. The reverse clamp for
motion −1 exists in the machine code but has no observed local setter.

The final backedge at 8005D9B0, including its delay slot, ends 6,664
reachable bytes. The next 52 bytes restore the ten saved registers,
reverse the 0xB0 frame and return. The stock tail scan found no
reference into that interval. The complete 6,716 bytes matched with
the single-function GCC debug profile. Source boundaries between
loading the frame dimensions and multiplying the segment index retain
four hazard nops. Conversely the meter ratio and scaling belong together.

```sh
python3 tools/trial.py "$ROM" gameplay_hud stage_start stage_start_w1 fortress_start
python3 tools/register_constraints.py
python3 tools/run_trace.py gameplay_hud "$ROM"
PYTHONPATH=tools python3 - <<'PY'
import os
from layout import read_rom
from workpkg import tail_references
print(tail_references(read_rom(os.environ["ROM"]), "global", 0x8005D9B8, 0x8005D9EC))
PY
```

The trial above checks nine existing functions plus the HUD. The
[bounded probe](../../../../tools/traces/inventory/trace_gameplay_hud.py) compares stub calls,
submitted node bytes and final RAM outside this stack frame across
five incoming fp values, including the equality case. With and without
the opponent, all twelve passes agreed. It also tests the hidden
threshold separately. These synthetic checks isolate the process and
make no assumptions about a scheduler's initial fp.

## Global 8005D9EC–8005DA5C

The [previous hold](../../../research/held-boundaries.md) had neither a closed predecessor
nor a successor anchor. The HUD now supplies the complete preceding
epilogue and [Omega VII](../07/omega7-scaling.md) established both following
scaling routines. A new cross-build check independently corroborates the
entry. In the SLUS-00476 resident image verified by
[ports.load_ps](../../../../tools/ports.py), 8007A818–8007A880 immediately precedes
both known scaling counterparts in the same order. Calls at 80029BF0,
80029E88, 8002A0E4, 8002A374 and 8002A5A0 supply an unsigned halfword in
a1 and move the destination into a0 in their delay slots.

Both implementations scale just the three bytes at offsets 4, 5 and 6
using signed low-word products divided toward zero by 128. The same
conditional bias and final delay-slot store survive different load
scheduling and N64 branch-likely use. No N64 incoming call, full record
type or halfword bound on the N64 multiplier is claimed. The Task 8A
review found no interior transfer and the 112-byte leaf has no open edge.

Run `python3 tools/trial.py "$ROM" scale_triples` for the three N64
functions in [this unit](../../../../src/n64/resident/math/scale_triples.c). A local bounded test
repeated the 48-byte Omega VII buffer check for this N64/PS1 pair with
all 256 offsets and the same factors plus −0x1234567, passing all 2,816
cases on each machine.

## Global 80054880–80054994 and two existing callees

The [N64 entry](../../../../src/n64/resident/combat/airborne_pair.c) occupies 276 unshared bytes
between the complete return of 8005480C and the stub at 80054994,
also called independently at 80054AF4. No direct stock entry use was
located. The independent PS1 resident interval 8005F288–8005F40C has
the same initial actor capture, helper call, displacement 0x1CCCC,
phase −0x10EB85, step 0x52B8, stream 30, rate 15 and wait loop.
Both pass the actor and five more words (13, 13, 0x8000, 5, −1) to
airborne motion. Both sign-extend the integer part of Y and install
the adjacent partner on the linked controller. The PS1 sound path
then differs. Each build has the same sequence of a stub, a four-word
helper and that partner after the return.

- The first call passes the incoming argument words through untouched.
  At N64 8005499C and PS1 8005F414, the [helper](../../../../src/n64/resident/combat/segment_wp_8005499c.c)
  saves those words and s4, calls masked removal and writes the words
  through the **incoming** s4. The stores in register order target
  +690, +69C, +698, +694 on N64, and +390, +39C, +398, +394 on PS1.
  This same 0x300 shift separates controller fields in the callers.
  The precondition is an aligned writable block still valid at the
  stores. No route proving the owner of that block is known. In
  particular the code does not load s4 from the current controller.
- The [partner](../../../../src/n64/resident/combat/segment_wp_80054a08.c), N64 80054A08 and PS1
  8005F480, compares signed low v1 against 160. It sets the integer
  part of X to 262 below that threshold or 57 otherwise, and Y to
  239. The caller installs this address rather than calling it
  directly. There is no evidence for a formal v1 parameter.

The [constraints](../../../register-constraints.md) replace two uninitialized
C reads in existing matches. The [paired probe](../../../../tools/traces/actors/trace_effect_pairs.py)
runs both caller prefixes through their actual four-word helpers,
intercepts masked removal and the motion callees, and stops at
installation. Two distinct synthetic s4 destinations and six v1 test
values passed on both builds. This verifies the register dependencies
and observable stores. It does not establish that gameplay supplies a
valid s4 or that either routine runs in a particular encounter.

```sh
python3 tools/trial.py "$ROM" airborne_pair segment_wp_8005499c segment_wp_80054a08 scale_triples
python3 tools/run_trace.py effect_pairs "$ROM" "$PS1_ZIP"
python3 tools/register_constraints.py
```

## Global 80060100–800604CC and shared child 8006085C

The three class 0x15 dispatches at Water 802F088C, 802F0950 and
802F09C8 use the same 80060100 entry. The last two reuse s0. They
supply signed endpoint words in +6F4 through +700, depth zero, counts
12, 7 and 3 and selectors 20, 20 and 21. The [splash identification](../01/omega-water.md)
uses the same selectors and palette in bank 60. The [new process](../../../../src/n64/resident/actors/splash_effect.c)
compares the signed spans, then randomizes along the longer one with a
quarter-range displacement on the other. X gets an extra 0xF00. Under
pressure the requested count shifts right by two, possibly to zero.
No palette or texture is released if actor preparation fails.

**Why the unchecked successor works on the observed routes.** The
[setup](../../../../src/n64/overlays/water/water_setup.c) calls 8002830C at 802ED45C and 802ED46C
for 802EE920 and 802EFD78 with no wait, removal or free between them.
If the second succeeded the first necessarily did too. Both insert after
the same current node. The sender therefore precedes a persistent
[process](../../../../src/n64/overlays/water/water_wp_802ee920.c) of its own class. Neither handle
escapes setup. The persistent node loops on two ticks without an exit,
class change or nested clone. It writes +6F4 at 802EEA28, 802EEA68
and 802EEA88, never reads that slot. The sender likewise remains 0x15.
Each burst is inserted after the sender and before that suffix.
Dispatch is cooperative and the burst does not wait before its clone loop.

I checked global and Water census edges for disrupting that order.

* Of 32 masked removals, exact-type kills miss 0x15. The low-type
  and full clears remove both when run by a third process. Neither
  member calls a clear. The pause, continue and [life transition](../../../../src/n64/resident/unclassified/8003/life_transition.c)
  paths either leave both or clear both. Both [isolation](../../../../src/n64/resident/mixed/controller.c)
  routes at 8002427C and 80073688 suspend dispatch of the old chain
  until rejoin at 800244CC and 80073BC8.
* The 15 pointer removals use menu handles, actor/controller links or
  enemy selections, including the victim passed at 800509F0 and
  80052A14 to 80061700. Neither Water setup return is retained. The
  four Water install_action sites and 802F0388 target the player.
  No global lookup targeting either Water process was identified.
  The five global swaps take snapshots of the same caller's successor
  across effect insertions with no intervening wait. No Water swap
  or swap by the sender or its persistent neighbor was found.
* This is a stock-route precondition, not a universal guarantee about
  controller lists. It assumes ordinary list integrity and no unknown
  indirect intervention. The [clone](../../../../src/n64/resident/mixed/controller.c) still can
  fail. At capacity the store takes the *previous* successor as its
  destination. If any child was already inserted this repeats the
  preceding backlink. Otherwise it can overwrite an unrelated node.
  With no successor and no free node this code would be invalid. The
  similar 800604CC has additional callers including combat paths for
  which the same suffix argument has not been established.

The [typed child](../../../../src/n64/resident/actors/segment_wp_8006085c.c) retains its original 480
bytes. Only the non-link portion is copied on allocation. Sixteen
three-tick waits refresh bytes +60 through +9F, apply 0x8000 to velocity Y
and clear flags bit 5. The child needs its source and parent to stay
live. On success it removes the copy and decrements the parent count.
A missed clone or failed child actor allocation can leave that count
positive indefinitely. No compensating decrement was introduced.

```sh
python3 tools/trial.py "$ROM" splash_effect segment_wp_8006085c water_setup water_wp_802ee920
python3 tools/run_trace.py water_successor "$ROM"
```

Five exact outputs. The [probe](../../../../tools/traces/stages/trace_water_successor.py)
executes the stock init prefix, adjacent setup clones and all three launch
slices at synthetic occupancies 3 through 65. It uses stock bank 60,
actor allocation, selector, animation and clone code with palette and
texture acquisition stubbed. No initial animation callback at 80030700
was observed. Counts and backlinks agreed in 189 cases, including writes
into the existing motion node at occupancy 65 for requests 12 and 7.
Six child slices cover actor failure and the complete successful wait
sequence. Two synthetic isolate, rejoin and removal tests exercise list
mechanics. These are bounded cases, not measured gameplay occupancy.

## Global 80064010–80064788

The [layer flash process](../../../../src/n64/resident/render/wind_flash.c) has one identified
launch, the class 0x15 clone at Wind 802ED510. The branch back to
80064080 at 8006474C and its delay slot end the 1,860 reachable bytes.
The next 52 bytes restore the saved registers, undo the 0x48 frame and
return immediately before 80064788. The stock tail scan found no interior
reference. The linked function matches all 1,912 bytes.

**The allocation belongs to the first dispatch.** This is an unchecked
call to actor_alloc. The evidence for space is specific to Wind startup.
First-dispatch order assumes wait-one clones expire on that pass
(`scheduler_extra <= 0x8000` at each test), as in the Water analysis.

1. After loading bank 80 the [Wind startup](../../../../src/n64/resident/world/stage_start.c) at
   8000F53C calls 8000D080, which reaches [80024520](../../../../src/n64/resident/actors/segment_wp_80024520.c).
   It installs the free head at 8010BD20 and writes 79 links with
   0x118 stride. Only the first four records matter here. The first two
   allocations are at 8000F584 and 8000F59C. The call at 8000F5F4 leads
   through player_create_controller and [fighter creation](../../../../src/n64/resident/actors/actor_spawn.c)
   to the third via actor_from_selector. The normal player kind at
   [startup](../../../../src/n64/resident/world/stage_view_init.c) is 4. The probe runs the actual
   primary animation start against bank 87.
2. The [overlay setup](../../../../src/n64/overlays/wind/wind_c.c) at 802ECE30 runs synchronously
   at 8000F684. The optional [texture groups](../../../../src/n64/resident/render/texture_groups.c)
   and scene processes are cloned **before** 802ED510. They therefore
   follow this process in dispatch order. No actor allocation or yield
   occurs in setup. A full controller pool can suppress the launch.
3. After insertion the only processes ahead of the effect in this
   dispatch are later successful clones from these same two routines.
   The stage launcher exits to its predecessor. With room for all of them,
   first dispatch runs 80017024 or 8001710C, then 80063C3C and 80071500
   except on selector 9, then 80061678, 80072800, 8004DBF0, 8005BFB0,
   8006363C, 800385A0, 8003BAF0 and 80064788. None allocates actors or
   launches children before its first wait. In particular, the enemy
   manager waits even when its startup counter is zero, the player phase
   is zero at 800385A0, and HUD initialization acquires textures.
   Later clone failures shorten that prefix. No earlier process can be
   inserted between this group and the effect by initial list order.
4. The process allocates once at 80064038, taking 8010C068 under these
   conditions. There is no allocation after it yields. This gives no
   space guarantee for effects launched during play.

**Shared records.** Actor render bit 0x200 selects the
[layer drawer](../../../../src/n64/resident/render/scene_layers.c) in [actor update](../../../../src/n64/resident/render/actor_update.c).
Bank 80 begins with 17 offsets. The first, 0x44, selects a 16-byte
header and six 24-byte pieces followed by a stop record. The drawer
reads X and Y at +4 and +8, subtracts the piece and layer origins
and adds the actor's channel values to the first three color bytes.
The flash process writes those same fields. Both now share the
[checked layout](../../../../src/n64/include/scene_layers.h). See also
[Omega VIII](../08/omega8-scene.md) for texture and selector constraints.

* Rolls 6–16 select a single piece, index 0 or 1. After a delay of
  64 or 128 ticks it starts at RGB 80. Over 41–60 two-tick steps its
  components fall by one. The occasional 512-unit X switch alternates
  direction, with slots 100/101 on tag 13.
* Rolls 3–5 use index 3 and auxiliary indices 1, 0, 4 and 5 from
  800A16A0. They play slot 99 and enqueue one white quad with corners
  at ±160, ±120. Rolls 1–2 use index 2 with a single neighbor. The
  stock random range plus 10 is 11–18, so the retained less-than-nine
  test chooses neighbor 0. This version uses slot 104.
* Both grouped variants dim the primary by eight and its companions
  by two over 26–30 steps. All affected pieces end with the primary's
  original RGB. The sound block at 802F6990 is in Wind RAM and is
  also updated by [the event process](../../../../src/n64/overlays/wind/wind_event.c).

```sh
python3 tools/trial.py "$ROM" wind_flash wind_c scene_layers stage_start
python3 tools/run_trace.py wind_layers "$ROM"
python3 tools/run_trace.py scene_draw "$ROM"
python3 tools/register_constraints.py
```

Fourteen exact outputs. The [startup probe](../../../../tools/traces/stages/trace_wind_layers.py)
covers the [nine selectors](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Stage-Catalog-Wind.md)
and both final launcher choices. Twenty more cases fill the controller
list to vary the number of later clones. It executes startup from the
actor reset, the actual overlay, exit through unlink, and each scheduled
prefix to its first wait. The scheduler cursor is advanced manually.
The fixture uses empty scene groups, synthetic scene and trigger data
and stubs for loading, display, texture/palette and sound services.
A second slice forces valid random results and checks 18 cycles for
timing, sound calls, node contents, colors and positions. These checks
do not emulate rendering or establish the intended weather effect.

## Global 80061F44–80061FB0

These [three loops](../../../../src/n64/resident/runtime/effect_waits.c) have no demonstrated incoming
transfer. As for [Omega VII's loops](../07/omega7-loops.md), admission relies
on [independent cross-build evidence](../../tasks/task8c-handoff.md#evidence-standard-used).
The PS1 resident neighbors establish the sequence despite the large
difference in drawing code.

| N64 entry | PS1 entry | Shared behavior and extent evidence |
|---|---|---|
| 80061700 | 8007F168 | A 0xB8 frame, +714/+414 then actor +6E0/+3E0, kind 11 at +78 bypasses a clear at +654/+354. Both also guard actor and controller removal with kind 11. The complete restores end at the next entry. This predecessor remains outside the match. |
| 80061F44 | 8007FA14 | A separate frame followed by a recurring two-tick wait. The PS1 form also calls 8009A418 and emits drawing work. The N64 jump at 80061F54 returns to 80061F4C. The following 16 bytes restore ra and the 0x40 frame and return. |
| 80061F6C | 8007FD8C | Both wait 30, zero the three halfwords at sp+3C, +3A and +38 in that order, then loop with a two-tick wait. PS1 again uses 8009A418. N64 jumps at 80061F90 to 80061F88 then has a separate 16-byte restore for the 0x58 frame. |
| 80061FA8 | 80080308 | Both place a jump to its own PC with an empty delay immediately after the second return. This resolves the [open jump](../../tasks/task8a.md) concern. No outgoing edge reaches the next process. |
| 80061FB0 | 80080310 | Both clone 0x15, switching entry on actor kind 11 and adding 0x1800 to +718/+418 for that kind only. Six direct PS1 calls include 80058B38 and 80064230. |

Only the two back edges and the self-jump appeared in the N64 reference
sweep. The two C frames preserve stack space without assigning graphics
types to N64 locals. The spin has no frame, yield or return. Purpose and
gameplay reachability are unknown. All three entries are partial.

```sh
python3 tools/trial.py "$ROM" effect_waits segment_wp_80061fb0
python3 tools/run_trace.py effect_pairs "$ROM" "$PS1_ZIP"
```

All four outputs match. The probe checks the flanking returns, wait
arguments, cleared locals, loop targets, spin and both successor paths.
It bypasses PS1 drawing between setup and the final wait in each loop.

## Uncredited leads

* **800604CC–8006085C** matched 912/912 bytes in a local GCC trial.
  Recreate from [the Water emitter](../../../../src/n64/resident/actors/splash_effect.c) with signed
  spans instead of magnitudes, [debris colors](../../../../src/n64/resident/unclassified/8005/debris_motion.c),
  selector 0xF8C at 80291C10 and a two-tick wait before release. Keep
  `request + 57` in an unsigned temporary before subtracting the sum of
  live and requested counts. At live + request + 1 ≥ 59 this still
  forces at least one attempt. A successful 65th controller can thus
  enter with no free record. If also last, the first failed child leaves
  no target for the +6F4 store at 800607A0. Neither the
  [8004F164 launch](../../../../src/n64/resident/combat/hit_reactions.c) nor the
  [two launches at 800566AC](../../../../src/n64/resident/actors/uppercut_bursts.c) supplies
  Water's persistent successor proof. Exclude this combination or prove
  backing before admission. This is a conditional hazard, with no
  demonstration that gameplay reaches it.
* **80057D24–80057D64** contains eight bare returns, as does PS1
  80062B40–80062B80. Pointers at N64 800A1224 and 800A12E8 and PS1
  800AE2A4 and 800AE368 identify the flanking reaction handlers. Both
  predecessors pass the same airborne parameters and both successors
  clone class 0x100 and store 5. No individual call contract was found
  for the intervening returns.
* **80061700, 80060E68 and 80061220** store to actor +98 and +8C
  even on failure. The +8C store occupies the branch delay slot. A
  compiler match or emulated write to a low address would still leave
  the actor supply question open.
