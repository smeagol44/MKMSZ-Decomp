# Resident action helpers

The four initial entries have independent [boundary evidence](../../tasks/task8c-handoff.md#evidence-standard-used)
in both US builds. No live invocation or historical symbol name is inferred.
All intervals are exclusive at the end. Both versions have discrete prologues
or leaf bodies with the same distinctive operations in the same neighborhood.

| N64 global | PS1 SLUS-00476 | Bytes on N64 | Operation |
|---|---|---:|---|
| 8003433C–800343E8 | 80046D58–80046E18 | 172 | Nearest eligible controller facing |
| 80034550–80034578 | 80046FAC–80046FD4 | 40 | Wait indefinitely in 4096-tick blocks |
| 8003CBF4–8003CCA8 | 80064934–800649E4 | 180 | Age-gated action dispatch |
| 8004A7B0–8004A888 | 80073258–8007332C | 216 | Two-mask input record scan |

A full-body scan with `workpkg.tail_references`, skipping each body's own
ROM range, found only the eight words at 800AD6C0–800AD6DF for the
8003CC6C switch. Its existing [placement](../../../../config/switches.tsv) verifies
with the new C. No other owner overlapped these ranges in
`workpkg.occupied` before promotion.

## Corroboration and contracts

* The [Omega VIII lead](../08/omega8-projection.md) follows a complete return and
  precedes the current actor's facing test that chooses +E0 or +2C using
  controller bit 0 at +6BC on N64 and +3BC on PS1. The new
  [scan](../../../../src/n64/resident/actors/nearest_facing.c) requires a finite controller list and
  live actors for comparisons. Only types 2–5 with action other than
  0x502 participate. Starting with a strict 0x20000 cutoff preserves the
  first tie. Both builds wrap subtraction and signed negation. In particular
  the 0x80000000 difference stays negative and wins. X equality expects
  render bit 4 clear. A separate facing local left four different words.
  Reusing the delta after saving the distance and shifting the comparison
  in its own statement recovers the N64 register allocation.
* The [wait loop](../../../../src/n64/resident/runtime/controller_park.c) sits between the one-call stream
  offset wrapper and removal of the controller's attachments. Both frames
  save ra at sp+10, call the wait helper with 0x1000, jump back to that
  call and have the same four dead restore/return words. N64 has a padding
  nop before the frame. Its 24-byte frontier ends at 80034568. The
  16-byte extension passes the [loop checks](../07/omega7-loops.md) with back
  edge 80034560 to 80034558, one final return and no delay or tail
  reference. The caller must be a schedulable controller.
* The [timed dispatcher](../../../../src/n64/resident/combat/timed_action.c) follows a mode-zero action
  call and precedes a comparison selecting argument two or three by actor
  identity. Both builds pass the current controller's actor as the unused
  second argument to the [elapsed-time leaf](../../../../src/n64/resident/combat/segment_wp_8004aa28.c).
  N64 8003CC28 is its only static call. The leaf reads the timestamp
  through a0, takes the low 16 bits of frame minus timestamp, or returns
  0x780 if the timestamp is zero. The dispatcher requires a live current
  controller and timestamp. Above the unsigned limit it maps kind 8 and
  up to zero. Only 0 and 1 reach the [installer](../../../../src/n64/resident/platform/segment_wp_80049d14.c),
  which requires a linked target and valid action entry.
* The [record scanner](../../../../src/n64/resident/combat/check_input_records.c) follows the four-type
  action search and precedes the two-input history test. Both versions
  stride by 44 and end at a zero first mask. The [shared layout](../../../../src/n64/include/action_trigger.h)
  also occurs in [8004A0E0](../../../../src/n64/resident/platform/segment_wp_8004a0e0.c). This scanner
  ignores kind and directly calls +C on the first accepted sequence,
  unless a nonnull +8 test returns 0x4000 and ends the controller. Require
  a terminated table with valid callbacks and bounded sequence data.
  Keeping a copy of the side argument preserves GCC's two low-half masks.

## Replay

```sh
python3 tools/trial.py "$ROM" nearest_facing controller_park timed_action check_input_records \
    segment_wp_8004aa28 segment_wp_8004a0e0 segment_wp_8004a888 segment_wp_80049d14
python3 tools/action_contracts.py "$ROM" "$PS1_ZIP"
```

The [probe](../../../../tools/action_contracts.py) exercises 54 paired calls with
synthetic records. It executes stock list traversal, switch tables,
elapsed-time subtraction and zero-limit input checks. Waits, test and
entry callbacks, controller exit and installation are intercepted. These
checks establish neither scheduler behavior nor use by a live stage.

## Player approach reaction

Global 80044598–800447BC adds 548 bytes with direct installation evidence.
The [canonical enemy analysis](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md)
identifies Fortress selector 0x1B and the normalization of process types
0x71–0x74 to 2–5. The [slot launcher](../../../../src/n64/resident/unclassified/8007/segment_wp_800719f0.c)
and [spawn process](../../../../src/n64/resident/actors/character_spawn.c) show those writes.
[Fortress 802F11F4](../../../../src/n64/overlays/fortress/fortress_wp_802f11f4.c) independently scans
types 2–5 for an actor of kind 0x1B.

* Resident [80056D50](../../../../src/n64/resident/combat/action_dispatch.c) restarts kind 0x1B at
  [80044874](../../../../src/n64/resident/unclassified/8004/segment_wp_80044874.c). That controller clones
  800447BC at 800448B4, sets action 0x303 after its optional animation,
  then keeps yielding. It can request the same child again at 80044940.
  On the installation path the child already exists. It waits for player
  action 0x303, [installs 80044598](../../../../src/n64/resident/mixed/player_status.c) on the
  player and exits. The parent stays linked in this sequence.
* The [reaction](../../../../src/n64/resident/combat/approach_reaction.c) requires a live player and
  at least one other active type 2–5 controller with a live actor,
  retained across waits. It picks by ascending type. Multiple opponents
  can make the chosen controller differ from the parent. The stock code
  has no fallback if there is no such slot. Nothing in this analysis
  guarantees arbitrary external removal or reuse is safe.
* Wait for both 20 one-tick iterations and target action 0x303. After a
  facing update, apply signed velocity ±0x50000 until wrapped signed
  horizontal magnitude is at most 0x6E00. The reaction stops the actor,
  plays phases 3 and 3 separated by 20 ticks, faces the other actor
  toward the player and installs [800443B0](../../../../src/n64/resident/unclassified/8004/segment_wp_800443b0.c)
  on it. Equal X sets the other actor's bit 4. PS1 8006CA38 independently
  has the type search, waits, 0x6E01 strict comparison and target update.

The same probe also drives 16 N64 combinations of slot, direction and
readiness tick. It seeds the list, runs 80056D50, 80044874, 800447BC
and 80044598 as separate slices and checks both installations, direction,
speed, exact distance threshold, waits and phase calls. It uses stock
cloning, removal, lookups, velocity stores and reaction installation.
Context transfers, waits, the 80053028 setup, facing, stream, animation
and sound helpers are intercepted. No competing process unlinks the
target in this experiment. A successful run does not prove pool capacity.

```sh
python3 tools/trial.py "$ROM" player_status approach_reaction action_dispatch \
    segment_wp_80044874 segment_wp_800443b0
```

## Nonblocking controller read

[80001D3C–80001ED8](../../../../src/n64/resident/platform/segment_wp_800019f0.c) adds 412 bytes in the
same unit as the blocking reader. This N64-specific post-return entry
has no known live caller. Its boundary rests on independent local anchors.

* The direct calls at 8003C3A0 and 8003C564 bound it with the matched Pak
  read and write wrappers at 80001D08 and 80001ED8. Each wrapper has
  its own 52-byte body and returns to its own caller. The entire gap is
  one 0x20-byte frame saving and restoring ra, s1 and s0. All return
  paths join at 80001EB8. No external reference to the gap was found.
* 800142C4 anchors [800019F0](../09/omega9-actors.md), the separate blocking
  reader. Both call [verified](../../../../config/sdk_verified.tsv) osRecvMesg
  and osContGetReadData with the same queue and pad buffer. The polling
  frame selects nonblocking receive, tests for -1 and, on success, calls
  8008B220 on the queue after obtaining the sample. The standalone helper
  at 800019C8 has the other call to 8008B220. Its behavior is consistent
  with read-start. No additional SDK symbol is claimed.
* All 312 bytes of translation and cache handling at 80001D88–80001EC0
  agree with 80001A20–80001B58 after accounting for four local absolute
  jumps. Both use the first record of a four-port buffer. Six bytes per
  record agree with [OSContPad](https://github.com/decompals/ultralib/blob/e24c836796df4bf520ff8b11a5c9d2cea3a66cbd/include/PR/os_cont.h)
  and the next global at 802C1968. Error 12 is treated differently from
  4 or 8. The comparisons require exact equality.

The [input probe](../../../../tools/traces/actors/trace_actor_contracts.py) checks the anchors,
translation equivalence, call order, receive modes, the empty queue and
180 paired cases around both stick thresholds. It supplies decoded
pad records and intercepts three services without simulating SI hardware.

```sh
python3 tools/trial.py "$ROM" segment_wp_800019f0 segment_wp_80001d08 segment_wp_80001ed8 controller_io
python3 tools/run_trace.py actor_contracts "$ROM"
```

## Rope contact

[800258FC–80025E48](../../../../src/n64/resident/combat/rope_contact.c) adds 1,356 bytes. The
[canonical geometry findings](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md#stage-geometry-file-minimap-investigation-2026-11-30)
identify table C. [80024BA8](../../../../src/n64/resident/combat/stage_collision.c) supplies
the indexed record, actor, index and player controller at the only
external transfer found, 80024CA8. It passes the index in a2 and also
retains it in s0. This explains a seemingly uninitialized point index.

* The Y band runs from the first point through 96 past the last. In
  the first 96 units the scan can use the incoming **rope index** as
  the previous point. At the far boundary it can read slot count.
  Both fit the 16 physical slots. Decoding all 12 geometry packages
  gives 18 records with indices 0–7, counts 2 or 8 and 16 initially
  active. [Earth's replacement](../../../../src/n64/overlays/earth/earth_first_lift.c) shortens
  point 1 and [Temple](../../../../src/n64/overlays/temple/temple_late.c) activates a dormant rope.
  Neither changes the slot count.
* [800366B4](../../../../src/n64/resident/combat/segment_wp_800366b4.c) and the parallel loops in
  e.g. [Water](../../../../src/n64/overlays/water/water_setup.c) copy +10 through +37, normalize
  the working active field and launch 80036964 as type 0x180 + index.
  Its first pass copies the origin and both endpoints, sets the working
  count to two, records the index and clears the partner. Do not assume
  the working points stay in this state.
* An inactive record returns zero. Outside the band an active record
  returns whether the controller is attached. In band an existing
  attachment computes an unused projection and sets floor Y to 0x7FBC00.
  Zero-length edges can leave stack words unchanged in both paths.
  [State constraints](../../../register-constraints.md) preserve those words.
* New attachment uses the working endpoint when below it, otherwise
  X plus the signed low product of relative Y and +670 shifted right
  17. Crossing in either direction suffices unless bit 0x8000 is set.
  The alternative distance test is strictly less than 32. The signed
  direction tests use raw motion even after normalization. Attachment
  clears a former partner link, sets both links, initializes rope
  state at +65C through +674, clears actor motion and installs
  [80025E48](../../../../src/n64/resident/unclassified/8002/segment_8002_b.c) to request state 1.

The [stock probe](../../../../tools/traces/stages/trace_rope_contact.py) checks the caller on
a disabled table, executes the generic spawn loop after texture setup,
and runs each child to its first active test with synthetic free actors
and palette acquisition intercepted. It checks 25 contact cases per
record, including zero edges with nonzero prior stack contents,
crossings, signed product wrap, boundary points, action and flag gates,
old partners and installation. These use real lookup and installation
with controlled inputs. The probe does not run a full stage or establish
that capacity always suffices. Contact requires the corresponding live
noncurrent process, valid links and actor bounds. Stock has no null
fallback for the required lookups.

```sh
python3 tools/run_trace.py rope_contact "$ROM"
python3 tools/trial.py "$ROM" rope_contact stage_collision decision_resume \
    segment_wp_800366b4 temple_late water_setup controller segment_wp_80027e90 \
    segment_wp_80070934 segment_8002_b actor_lifecycle
python3 tools/register_constraints.py
```

## Earth lift replacement needs another actor

The two transitions inside [Earth's first lift](../../../../src/n64/overlays/earth/earth_first_lift.c)
at 802F0C3C and 802F12F0 both remove class 0x180, shorten the endpoint
halfword at +42 by 0x1356 and relaunch 80036964. They then insert the
next lift process before the new rope. The controller record can be
reused immediately. The old actor stays on the active list and still
points to the working record at 80111530.

Run `python3 tools/run_trace.py rope_replacement "$ROM"`. The [probe](../../../../tools/traces/stages/trace_rope_replacement.py)
uses the first Table C record in [Earth file 35](../09/omega9-stages.md),
the stock pool initializers, actor insertion and both masked removal
and clone paths. It supplies the list order and palette result, holds
78 or 79 other actors and runs the replacement before any intervening
process can release an actor. With one free actor the new allocation
consumes the last record. With none the layer read at 800246A4 would
use address 0x5C. The probe stops before that load.

This distinguishes two pool contracts. A successful replacement clone
cannot guarantee an actor. The fixture establishes neither gameplay
pressure nor actual sibling ordering under dispatch. Before promoting
the 3,760-byte global process, bound the actor pool through each of the
eight identified launch sites, including these two late replacements.
