# Absolute Zero · Omega

[Coordination and review](https://github.com/smeagol44/MKMSZ-Decomp/issues/68) · [Progress history](../../../progress-history.tsv)

Coverage uses disjoint USA Rev. 0 CPU ranges keyed by bank and entry.
The fixed denominator is 811,908 bytes. Ten percentage points require
81,190.8 bytes, or **81,192** rounded up to a whole instruction. The
target is **437,400** bytes. The totals below describe verified trees.
An open PR contributes nothing to merged main until accepted.

| Tree | New exact functions | Added bytes | All exact | Matching bytes | Gain in points | Bytes left |
|---|---:|---:|---:|---:|---:|---:|
| b2a03e3 after #67 | 0 | 0 | 1,640 | 356,208 | 0 | 81,192 |
| [Resident #69](https://github.com/smeagol44/MKMSZ-Decomp/pull/69) | 11 | 7,808 | 1,651 | 364,016 | 0.9617 | 73,384 |
| [Stages #70](https://github.com/smeagol44/MKMSZ-Decomp/pull/70) | 16 | 14,144 | 1,667 | 378,160 | 2.7038 | 59,240 |
| [Engine #71](https://github.com/smeagol44/MKMSZ-Decomp/pull/71) | 15 | 9,552 | 1,682 | 387,712 | 3.8802 | 49,688 |
| [Events #72](https://github.com/smeagol44/MKMSZ-Decomp/pull/72) | 17 | 23,092 | 1,699 | 410,804 | 6.7244 | 26,596 |
| [Reactions #73](https://github.com/smeagol44/MKMSZ-Decomp/pull/73) | 14 | 11,324 | 1,713 | 422,128 | 8.1191 | 15,272 |
| [Actions #74](https://github.com/smeagol44/MKMSZ-Decomp/pull/74) | 18 | 18,360 | 1,731 | 440,488 | 10.3805 | 0 |
| [Sequences #75](https://github.com/smeagol44/MKMSZ-Decomp/pull/75) | 14 | 3,456 | 1,745 | 443,944 | 10.8062 | 0 |

## Verification

Every listed tree passed the stock comparison for assembly, mixed and
external SDK. The common SHA-256 is
`9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
The initial 1,642 report rows include 1,640 exact functions and two
assembly fallbacks. The comparisons preserve the entire original report,
including both nonmatches. External SDK bytes and reconstructed data
never enter the numerator. No game execution is claimed.

Use the [pinned dependencies](../../../research/sources.md) and the [build instructions](../../../../README.md#build).
With the local stock file at baserom.z64 and ultralib at ../ultralib,
run the following on each revision. Keep a copy of the baseline report
outside build before changing revisions. Use separate checkouts for
parallel runs because the compiler and test suite share scratch names.

```sh
make census
cmp config/census.json build/census.json
make test
make verify
python3 tools/progress.py --census
make verify-sdk
python3 tools/progress_dashboard.py --check
# Save build/functions-O2.json as ../baseline.json on b2a03e3 first.
python3 - <<'PY'
import json
from pathlib import Path
base = json.loads(Path('../baseline.json').read_text())
now = json.loads(Path('build/functions-O2.json').read_text())
assert len(base) == 1642 and now[:len(base)] == base
hashes = dict(reversed(line.split()) for line in Path('config/matches.sha256').read_text().splitlines())
assert hashes == {r['scope'] + '/' + r['name']: r['sha256'] for r in now if r['exact']}
print(len(hashes), sum(r['emitted'] for r in now if r['exact']))
PY
```

## Resident processes · #69

The [combat notes](omega-combat.md) cover six processes (3,596 bytes).
The [scene notes](omega-far.md) cover two connected reactions (1,380).
The remaining three entries below came from contiguous, closed,
unshared ranges in the original census. All use GCC 2.7.2 at -O2.

| Entry | Exclusive end | Bytes | Independent root |
|---|---|---:|---|
| 8000D940 | 8000E000 | 1,728 | Class 0x15 clone at 8000E190 and seven other stage starts |
| 800145D8 | 8001481C | 580 | Direct call at 80012E60 |
| 80016B10 | 80016D1C | 524 | Direct call at 8000D2A8 in the process launched at 80035EC8 |

* **Loading panel.** Keep the last position and draw calls inside each
  arm. Factoring them into common assignments lets GCC merge the preceding
  draw, shortening the function by 108 bytes. The twelve slots at
  800AA2F0 include two defaults at 6 and 7. All 48 bytes of the relocated
  table were verified independently. The actor return is stored unchanged
  without dereference. The two empty callees at 800707CC and 800707EC
  now accept the arguments emitted here and in stage_start_boss_rooms.c. The
  latter takes an address at sp+0x18 and reads no bytes. The eight bytes
  before that local have unknown purpose.
* **Input setup.** Stock performs sixteen interleaved halfword writes
  per bank. The menu view of 801114C8 covers only the first eight.
  Keep the high-bit mask unsigned. The short cast before widening the
  first sample makes GCC sign-extend it across the second call. 8008E910
  reads CP0 Count on each call. The second seed takes bits 5–20.
* **Fresh-flow initialization.** The two option reads are unsigned at
  800A5FAC and signed at 800A5FAA. The latter is reduced by one for
  lives. Preserve the repeated resets, including two clears of 800EEC1C.
  A bounded search over the first seven independent stores using
  tools/order_search.py with seed 1 recovered the saved-register load
  order. No fixed register or compiler flag was needed.

## Six stage banks · #70

| Scope | Functions | Bytes | Evidence |
|---|---:|---:|---|
| Bridge | 1 | 1,212 | 802EF810, described below |
| Earth | 3 | 2,928 | [Setup, triggered effects and stream changes](omega-earth.md) |
| Prison and Temple | 4 | 4,600 | [Position loop, gates and trigger motion](omega-stage.md) |
| Water | 3 | 1,564 | [Music and contact](omega-water.md), [orbit](omega-water-orbit.md) |
| Wind | 5 | 3,840 | [Attacks](omega-wind.md), [region](omega-wind-regions.md), [setup](omega-wind-encounter.md), [selection](omega-wind-selection.md) |

Bridge 802EF810–802EFCCC is contiguous, closed and unshared. The matched
Bridge parent 802EF1AC passes the entry at 802EF3F0 with class 0x4F.
It sets arg0 to slot 0 or 1 and the following two words to the regions
and IDs arrays. [Task 13](../../tasks/task13.md) establishes that the clone copies all
three. The child reads signed halfword indices and adjusts the word at
+0x30 of the selected 0x48-byte record. The next read uses the slot again
to index the enable byte. The two six-step sequences differ in their last
waits. The final step restores the flag and exits without a wait. Compare
[the child](../../../../src/n64/overlays/bridge/bridge_pulse.c) with [its parent](../../../../src/n64/overlays/bridge/bridge_hazard_regions.c).

Water's two fade sequences retain the negative final volume step. Their
post-decrements and the existing per-unit debug profile reproduce the
load and multiply gaps. Wind's six-slot selection table adds 24 bytes of
verified data outside the coverage count. Its 802F5534 callee accepts
the two observed arguments and still ignores both. Independent relocation
checks used clean linker directories. The assembly, mixed and external
SDK builds all passed with all 1,653 previous report rows preserved.

## Engine and combat · #71

The [eight math entries](omega-matrix.md) complete 80070828–80071088,
including the two previously matching functions inside that interval.
The two normalizers preserve the zero-length path that leaves the output
untouched. The [password screen](omega-password.md) retains two impossible
mask tests and the stock cursor edge case. Four more entries cover the
[armed projectile](omega-armed-projectile.md), [separation](omega-separation.md)
and [combo parser](omega-combo.md). Together these groups add 7,688 bytes.

Two more global entries are contiguous, closed and unshared in the
starting census. Both match at the usual -O2 without register bindings.

* [Stage view setup](../../../../src/n64/resident/world/stage_view_init.c), 80016D1C–80017024,
  adds 776 bytes. Seven callers start with 8000E0EC and 8000E818.
  Keep both stores of -0x10000 to 80111E48 and both values written
  to 800BF2AC. The six calls at 80016F14 through 80016F58 use the
  argument words of the empty routines 800707EC and 800707FC.
  To recover scheduling, separate the independent stores by whether
  they use v0. Interleave the two groups while preserving order inside
  each. Moving the last use of 0x400 before the 0x4800 assignment
  shortened its live range and resolved the final six register differences.
* [Aerial slam](../../../../src/n64/resident/combat/enemy_ground_specials.c), 8003D3D4–8003D814,
  adds 1,088 bytes. The direct call at 8000C5A0 is in decision_calls.c.
  The actor positions use wrapping word arithmetic. The two passes
  differ in both the controller action and the wait. Writing the
  condition as pass != 1 produces the branch-likely at 8003D790
  with its argument 4 prepared only on the taken path. Keep the
  restart destination 8004A0AC and the original trailing wait.

All 135 tests passed and the three builds retained the 1,669 earlier
report rows. The campaign's remaining allocation questions are tracked
in [#68](https://github.com/smeagol44/MKMSZ-Decomp/issues/68).

## Stage events · #72

| Bank | Functions | Bytes | Evidence |
|---|---:|---:|---|
| Bridge | 6 | 4,472 | [Approach, frame loop, action chain and recoil](omega-passages.md) |
| Earth | 1 | 2,188 | [Motion](omega-earth-motion.md) |
| Fire | 2 | 1,456 | [Process](omega-fire.md) and [triggers](omega-fire-triggers.md) |
| Fortress | 3 | 5,964 | [Initialization](omega-fortress-init.md), [lifts](omega-fortress-lifts.md), [encounters](omega-fortress-encounters.md) |
| Prison | 1 | 1,688 | [Passage](omega-passages.md) |
| Water and resident child | 2 | 1,772 | [Splash](omega-water.md), [cross-bank writes](omega-water-banks.md) |
| Wind | 2 | 5,552 | [Dispatch](omega-wind-event.md) and [platform process](omega-wind-platform.md) |

The 69-slot Wind dispatch and ten-slot child table were verified in
order. Neither contributes text bytes. The signed displacement at
80002D28 gives 802E8228 as the trigger count address. The Wind evidence
records why the 802F8228 spelling in external notes is incorrect.
Fortress uses one 0x18-byte encounter record view in two units. The
actual entry is 802EFDA8. The alternative label eight bytes later
misses the progression read. The paired empty callees 80064AA4 and
80064ABC accept two and one arguments across eleven direct sites.

All 1,684 previous report rows were identical in the integrated build.
All 135 tests and the three stock comparisons passed. The unresolved
nullable process paths remain in assembly.

## Resident reactions and Fire resources · #73

| Group | Functions | Bytes | Evidence |
|---|---:|---:|---|
| Strike and life paths | 3 | 2,076 | [Uppercut, life transition and rising strike](omega-strike-processes.md) |
| Combo and reactions | 4 | 3,544 | [Driver](omega-combo-driver.md), [launches](omega-launch-reactions.md), [contact](omega-contact.md) |
| Earth resident paths | 3 | 2,296 | [Encounter, attack and falling actor](omega-earth-encounter.md) |
| Fire | 2 | 2,196 | [Setup](omega-fire-setup.md) and [platforms](omega-fire-platforms.md) |
| Debris | 1 | 692 | [Failure path](omega-debris.md) |
| Fresh start | 1 | 520 | [Frontend](../../../../src/n64/resident/ui/new_run.c) |

Three independent class 0x15 clones at 80035EC8, 80076044 and 800793F8
supply 8000D260. The closed, unshared range ends at 8000D468. Both
palette uploads retain their original arguments. A single register
binding keeps the temporary table in s1 across the call to load file
0x5F. GCC otherwise trades s0 and s1 in seven words. This is counted
as constrained C. The 0x30 bytes between the outgoing area and the
saved registers are untouched. The purpose of that space is unknown.

[Resource declarations](../../../../src/n64/include/resource_calls.h) keep the word-size
arguments at Fire setup and the explicit narrowing in the other callers.
The file-size declaration now agrees with the int return in 80065CE0.
The [actor slot](../../../../src/n64/include/actor_slots.h) preserves the stride and names
the halfword at +4. Neither change adds credit for existing functions.

The initial contiguous-link test rejected the combo driver and parser
in reverse source order even though each matched alone. The corrected
unit puts 8004D4C0 first and declares 8004D764 before its first call.
Clean reruns passed all 135 tests and all three builds with all 1,701
earlier function reports identical.

## Fortress and stage actions · #74

| Area | Functions | Bytes | Evidence |
|---|---:|---:|---|
| Fortress | 1 | 4,716 | [Boss process after the amulet](omega-fortress-boss.md) |
| Earth | 3 | 3,168 | [Action table](omega-earth-transitions.md) and [six-frame process](omega-earth-frames.md) |
| Fire | 1 | 1,520 | [Effects](omega-fire-effects.md) |
| Prison and Temple | 2 | 2,052 | [Two bank-specific entry chains](omega-passages.md) |
| Wind | 2 | 1,124 | [Push](omega-wind-push.md) and [retreat](omega-wind-retreat.md) |
| Resident | 9 | 5,780 | [Flight](omega-partner-flight.md), [fall](omega-fall.md), [camera](omega-shake.md), [grab](omega-earth-encounter.md), [model](omega-render.md) |

This is the first tree above ten points. The target is cleared by
3,088 bytes. All three builds matched and 135 tests passed. The entire
1,715-row report from #73 is unchanged.

The Fortress call at 800490AC needs independent bank evidence.
The amulet continuation, internal clone destinations, paired records
and four uses of the hit result establish that context. The detached
52-byte return belongs to this body, including the original restoration
of the 0x58-byte frame. Returning the result in 802ED478 accounts for
the callers' tests without changing its previous 216 bytes.

The Earth action-table walk identifies the texture process through
the loaded package and inherited frame count. The resident grab
at 80069A20 uses an initialized s1 local to preserve the original
boolean conversion. Its 924 bytes are classified as constrained C.
The Wind facing helper has mixed argument setup. The callers retain
their observed register behavior through a period C declaration. This
is a target-specific reconstruction.

## Sequence controls, rendering and verification · #75

The [eleven IDO matches](omega-wess.md) add 1,612 bytes. Querying by
sequence and querying by handle look similar, but return different
values on the initial failure path. Keep both wrappers' argument
forwarding, the active-slot count and the original interrupt nesting.
The SDK interrupt primitives remain external.

Two [rendering routines](omega-render.md) add 1,620 bytes. The producer,
suppressor and drain share an [upload record](../../../../src/n64/include/upload_queue.h).
Suppression skips older writes to the same destination. Single-upload
mode bypasses it. The gradient recalculates the inner edge between
primitives. The [vector iteration](omega-vector-root.md) adds 224
bytes using the existing GCC debug profile and the signed wide
division helper. All sixteen iterations remain in place.

The checks reproduced all three images, retained all 1,733 earlier
report rows and passed all 139 tests. Four new negative and positive
tests cover bank identity, immutable previous reports, non-exact
entries and digest validation. The earlier checkpoints used the
135 tests available on those branches.

### Repeat the cumulative check

Save the mixed build's functions-O2.json outside build on b2a03e3.
After the normal verification commands above, run the following on
this tree. Use a prior milestone's report and omit the points argument
for a per-PR breakdown.

```sh
python3 tools/verify_growth.py ../baseline.json --points 10
```

[The audit](../../../../tools/verify_growth.py) verifies all three image hashes,
the frozen denominator, each scoped interval against the mixed image,
all earlier rows and every digest. It compares integer byte counts
before rounding percentages. It consumes completed build outputs and
does not run the compilers or substitute for review.

| Scope | New functions | Added bytes |
|---|---:|---:|
| Resident | 62 | 36,304 |
| Bridge | 7 | 5,684 |
| Earth | 7 | 8,284 |
| Fire | 5 | 5,172 |
| Fortress | 4 | 10,680 |
| Prison | 3 | 3,812 |
| Temple | 4 | 4,528 |
| Water | 4 | 2,756 |
| Wind | 9 | 10,516 |
| Total | 105 | 87,736 |

The final verified tree clears the whole-instruction target by 6,544
bytes. The two existing nonmatches still use assembly. The stack is
for technical review in ascending PR order. No merge is assumed.

Of the 105 additions, 94 use GCC and 11 use IDO. Four GCC entries
use the existing debug profile (1,252 bytes). Two separate entries
use fixed registers (1,444 bytes), so the gain without those two
is still 86,292 bytes. The original assembly fallbacks are
actor_list_insert and func_8006A594, totaling 648 bytes. The compiler
warning set in the mixed build is unchanged from b2a03e3 after
normalizing line numbers. The external-SDK and mixed function reports
agree at every milestone.

### Review notes

For each checkpoint the implementation, manifest and digest set were
compiled in isolated work directories. The earliest two verification
runs preceded a report-only fix in tools/coverage_map.py. That fix
assigns human-readable subsystem groups to the new resident units.
No input to the compiler or linker changed. The test suite passed
on the corrected classifications. A comparison from a shared scratch
directory was discarded because parallel compiler jobs reused names.

Recheck the merge base if the stack is rebased. Each PR is based on
the preceding branch. Verify the effective diff at each step before
merging, especially if earlier commits are squashed.

## Open work

Keep 80044CB4, 80047E10 and Fire 802EEF98 outside coverage under the
[Task 13 findings](../../tasks/task13.md). The allocator can return zero, and the
first Fire sound message has an unresolved path around initialization.
8005EF5C and 800786C0 remain held as documented in [Task 11](../../tasks/task11.md).
Opus retains 80025ED4 and 80056A8C. Check #68 for updates before taking
new entries. No runtime trace or alteration of the original media is part
of this campaign.

### Leads retained for the next campaign

The following are **unpromoted**. Recheck them against the incoming
tree before allocating work. No experimental byte is in the totals.

| Candidate | Evidence still needed |
|---|---|
| Fire 802EE210 | Trace a potentially null clone through +0x6F4 to 8003ABF8. The consumer uses the pointer. |
| Earth 802ED05C and 802ED364 | Prove the current actor exists on the allocation failure path. The existing allocator evidence rules out assuming success. |
| 80023180 and 8002365C | A texture index of -1 would send a halfword write to 802E83E8. Establish the owner and semantics of that write. |
| 8005BFB0 and 80035578 | Resolve the first reads of incoming fp and s4 respectively. Do not invent an initial value. |
| 8000D468 | The first input comparison consumes incoming s7. The current trial also misses the exact double pad sample and scheduling. |
| 8007DEE8 and 80083CC4 | Establish the entry chain through 8007D9B0 and the division helper signedness respectively. |
| 8006881C and 8006A594 | The Earth callers still differ after the child matches. Review their separate frame and register choices. |

The recurring allocation questions were raised in #68. No promotion
exception has been used. The other research repositories remain
read-only in this campaign. The signed trigger-count correction is
recorded in [the Wind evidence](omega-wind-event.md) for their owners.
