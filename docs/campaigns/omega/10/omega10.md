# Omega X · Road to 80%

[Integration PR #150](https://github.com/smeagol44/MKMSZ-Decomp/pull/150)
starts from merged `ccd6925` through #149. The proposed build has
**2,184 exact functions and 665,152 / 811,908 matching bytes (81.9246%)**.
The gain is 76 functions, 52,812 bytes and 6.5047 percentage points.
The first word-aligned 80% threshold is 649,528. Work continued for
another 15,624 bytes beyond that threshold. Reaching 85% requires
690,124 bytes, another 24,972.

## What changed

Each addition belongs to one evidence file in
[the semantic ledger](../../../../config/semantics). The table joins the new
scoped starts in [the manifest](../../../../config/functions.tsv) to those
files and sums the exclusive ends minus starts. Reviews of older
functions in the same files receive no additional matching credit.

| New work and supporting evidence | Functions | Bytes | Established | Partial |
|---|---:|---:|---:|---:|
| [Voice processing, projection math and device access](omega10-audio.md) | 35 | 12,156 | 34 | 1 |
| [HUD, reactions, particles, Wind layers and waits](omega10-effects.md) | 9 | 10,748 | 4 | 5 |
| [Frame loop](omega10-frame-loop.md), [actions, pad reads and rope contact](omega10-combat.md) | 8 | 8,304 | 8 | 0 |
| [Water mechanisms and selector six](omega10-water.md), [Prison intro](omega10-prison.md) | 4 | 6,224 | 4 | 0 |
| [Model quads, texture panels and opponent camera](omega10-scene.md) | 4 | 5,708 | 4 | 0 |
| [Save listing, draw helpers, actor stride and two restarts](omega10-resident.md) | 11 | 5,584 | 9 | 2 |
| [Earth encounters and Fortress boundaries](omega10-stages.md) | 5 | 4,088 | 2 | 3 |
| **Total** | **76** | **52,812** | **65** | **11** |

By code ownership the increase is global 42,500 bytes in 67 functions,
Earth 3,964 in three, Fortress 124 in two, Prison 540 in one and Water
5,684 in three. Stage-specific behavior such as the Wind flash can
reside in global code. The local library candidates are independent
reconstructions of resident text. No external SDK code, padding,
switch data, historical implementation, PS1 bytes or research trial
earns new coverage. No maintained function falls back to assembly.
The denominator covers mapped CPU regions, with no estimate of the
total number of game functions.

## What unlocked the matches

* **Follow a value across the whole frame.** The [IX scheduling](../09/omega9-actors.md)
  and [display](../09/omega9-graphics.md) work exposed the input stack, process
  order and frame gates in the 5,380-byte dispatcher. It pops IDs in
  reverse order. An empty free list stops the drain. A suppressed action
  still consumes the ID. The path solver can leave its Y output untouched,
  including on the first locked pass. The source retains that stack word
  and the stock asymmetric lower bound in the X clamp. Fifteen bounded
  frame executions vary the modes, solver outputs and draw gates.
* **Test the first read of a reused register.** The 6,716-byte HUD
  reads the incoming frame pointer register in a comparison. Its delay
  slot refreshes remembered health on either outcome. The first equality
  path copies a value already present. The [HUD probe](../../../../tools/traces/inventory/trace_gameplay_hud.py)
  varied initial state over ten twelve-frame traces. Hidden Ice still
  recharges. For the pulse reaction, real save and restore carry
  controller +8 in a0 into the motion clear. The [24 cases](../../../../tools/traces/combat/trace_pulse_reaction.py)
  check five stores into that context. Substituting the player pointer
  changes the destination.
* **Find independent witnesses for complete extents.** Emitted inline
  copies, the called draw path and independent layouts close the three
  view helpers and four draw helpers around 80017180–80017F68. Some
  standalone copies have no known gameplay caller. The separate
  2,556-byte raw model emitter required actual raw faces and the direct
  texture path. [128 stock cases](../../../../tools/traces/render/trace_raw_model.py) include
  depth 32,847 narrowing to a negative halfword. Deduplicated scene
  data alone would have missed that behavior. Neighboring PS1 routines
  also distinguished two N64 wait loops and a spin. Their larger purpose
  remains partial.
* **Treat allocation as a property of the path.** The Water selector
  cannot be restored directly from a password or save. Its writer must
  have survived an uninterrupted run of eight earlier movement requests.
  That proves at least nine reachable controllers under the documented
  reset and timing assumptions. At most six are busy at the first
  selector-six clone. The [splash probe](../../../../tools/traces/stages/trace_water_successor.py)
  instead checks which existing node receives a write when a child
  request fails. Wind and Prison use narrower first-dispatch arguments.
* **Reconstruct the producer and consumer together.** The old split at
  80091004 starts inside a live frame. The installed callback at 80090FD0
  owns all 1,356 bytes, including the dispatch through 17 slots. Stream
  command 15 posts a type-12 pan update. It does not demonstrate a
  type-16 producer. Fifteen calls in eleven callers separately establish
  the three-argument diagnostic at 8008FB70. No original vendor name
  is claimed.

The [swap-profile extension](omega10-audio.md#delay-slot-swapping-and-switch-verification)
admits one isolated non-debug function with one placed switch and
checks local text relocations, unrelated sections, slot order and
linked bytes. The [negative tests](../../../../tests/toolchain/test_swap_profile.py)
guard those restrictions. Regenerating the switch catalogue found
four additional placements. Across all moved data, 228 bytes previously
passed through are reconstructed outside the matching numerator.
The [constraint inventory](../../../register-constraints.md) now also validates
floating-point register numbers. GCC debug-line scheduling remains
sensitive to line breaks in the projection and HUD units.

## Understanding and maintenance

| Independent measure | Merged intake | X |
|---|---:|---:|
| Descriptive names | 752 | 824 |
| Address-derived names | 1,356 | 1,360 |
| Established | 666 | 742 |
| Partial | 157 | 169 |
| Unclassified | 1,285 | 1,273 |
| Established matching bytes | 182,140 | 235,664 |
| Partial matching bytes | 55,544 | 58,048 |
| Unclassified matching bytes | 374,656 | 371,440 |

Of the 76 additions, 71 have descriptive names. The sole prior rename
is [burst_particle](../../../../src/n64/resident/actors/segment_wp_8006085c.c), with a scoped
[digest-backed migration](../../../../config/semantic-renames.tsv). Seven
previously unclassified functions became established and five became
partial. Four prior partial audio contracts became established. All
descriptions are project names. Established contracts now cover 35.43%
of matching bytes and partial contracts another 8.73%. The
[history](../../../../tracker/records/semantic-history.tsv) keeps these separate
from [binary progress](../../../progress-history.tsv).

The contract ledger grew from 295 to 406 records, now 58 types, 273
fields and 75 signatures. [Camera views](../../../../src/n64/include/frame_camera.h) overlap
the stage trigger window. [FrameOrigin](../../../../src/n64/include/frame_origin.h) permits
a single word reset and two signed halfword writes. The [path solver](../../../../src/n64/include/stage_path.h)
shares its tangent and retained output contract with the frame loop.
The 24 other functions in the camera and origin cleanup still match.
The [tracker](../../../../tracker/README.md) includes the refreshed census,
semantic and binary histories, receipts and eleven updated hold sizes.
No private probe outputs or generated site are checked in.

## What stayed out

Two Fire geometry launchers at 802EDCE0 and 802EE210 matched 1,328
and 316 bytes in an experimental build. The [geometry study](omega10-stages.md)
found that 49 reachable controllers suffice under its assumptions.
The [inventory probe](omega10-isolation.md) then exposed a problem
with assuming all 65 remain reachable. Moving one Start release
callback across the frame drain changes the result of quitting from
a nested pause. With 32 synthetic sleepers the control run restores
the list. The late run reaches the front end with one active and 32
free. The other 32 are still behind the saved link.

That result invalidates an unconditional full-list argument. It does
not establish that the event schedule occurs on hardware, that Fire
can be reached in that state, or that fewer than 49 always fails.
Both functions remain in assembly throughout the submitted history.
The tracker uses 1,292 and 280 exclusive flow bytes. Each trial also
emitted a 36-byte tail. None of these bytes contributes to the delta.

Other examples of decisions the next campaign can test directly follow.

* A second [particle burst](omega10-effects.md#uncredited-leads)
  reproduced 912 bytes in isolation. Even when the count is capped,
  the last controller can still request one child. A failed request
  may leave no successor for the store. The [Earth death sequence](omega10-stages.md#open-earth-successor-contract)
  also needs a successor after a wait. Check list order and recycling
  before assuming what a failed allocation implies.
* [Earth rope replacement](omega10-combat.md#earth-lift-replacement-needs-another-actor)
  can reuse a controller while the original actor stays linked. With
  synthetic pressure at both lift sites the replacement reaches a layer
  read with a zero base. [Two Prison processes](omega10-prison.md)
  also reached unguarded stores in five distinct synthetic failure
  cases. Neither experiment establishes a gameplay exhaustion rate.
* At [80073588](omega10-resident.md#hold-the-inventory-menu-at-80073588),
  the hardware shift uses five bits. The following comparison uses
  the whole item ID. Pairs (4, 33) and (1, 36) produce 12 and 1 in
  the bounded probe. Masking the full ID changes behavior. Masking
  only the shift inserts an extra instruction with the tested GCC
  profile. Keep the selector holds and the menu in assembly.

## Verification and reproduction

The implementation and dashboard checkpoint is
[`8b5f789f82ac2288a48752fb47db18c0c29f337e`](https://github.com/smeagol44/MKMSZ-Decomp/commit/8b5f789f82ac2288a48752fb47db18c0c29f337e).
The private build ran alongside the evidence write-up. Compared with
that checkpoint, its sole source difference was a corrected introductory
comment in frame_loop.c. Preprocessed output, compiler inputs, census
and dashboard were compared directly. The subsequent Earth probe,
gap annotations, tracker receipts and documentation change no production
input. Use the [N64 setup](../../../targets.md) and keep complete build reports
outside the checkout.

1. Rebuild `ccd6925` with `make n64-check` and `make quality`. Save
   build/n64-mixed-report.json and build/source-audit.json as the two
   intake files below. The compiler report SHA-256 is
   `09dae923fa40376e2cea357653f480318b966314ee67e6da7c4a03a6339d0413`.
2. Run the following in a clean checkout of the proposal. Use the
   [pinned baseline procedure](../../../targets.md) for the last growth check.
   The paired probes take the private unpacked PS1 ZIP. Each linked
   investigation documents its own smaller probes and their limits.

```sh
make n64-check PREVIOUS="$INTAKE"
make quality AUDIT_BASE="$INTAKE_AUDIT"
python3 tools/verify_growth.py "$OMEGA6_REPORT" --omega6
python3 tools/switch_data.py "$ROM" | cmp - config/switches.tsv
python3 tools/switch_scan.py "$ROM"
python3 tools/gap_audit.py "$ROM"
make behavior PS1="$PS1_ZIP" ROM="$ROM"
make test
python3 tools/progress_dashboard.py --check
python3 tools/tracker_data.py --check
PYTHONPATH=tools python3 -m unittest discover -s tests -p 'test_tracker*.py' -v
python3 tools/tracker_data.py
```

* **ROM preservation.** Assembly, mixed and external SDK builds
  reproduce the clean USA Rev. 0 16 MiB image with SHA-256
  `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
  The mixed and external compiler reports agree byte for byte at
  `401f137cccb04b896b55549ebf33969f8e64f08748192efb73243402080b756f`.
  The external image uses 14,256 SDK bytes including the 36-byte local
  queue alias. The tracker counts that alias once. No digest,
  scope or prior extent was lost. The cumulative comparisons cover
  intake, the accepted intermediate snapshots at 2,133 and 2,146
  functions and the pinned 1,960-function `c4710c7` baseline.
  Separately, all 2,157 retained rows from the 2,159-function
  experimental snapshot were unchanged. Its only exclusions were
  the two Fire trials above.
* **Review units.** Replayed the proposed commits in order with
  unit trials for changed C units and the constraint validator.
  Reviewed header users together. Census regeneration and the static
  dashboard check pass. The switch scan reports 33 matched dispatches
  and three for review across 39 vectors. Every new semantic row
  resolves to a scoped match and versioned evidence.
* **Tests.** The [checkpoint CI run](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50613962526)
  passed all 237 tests. The [tracker run](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50613962436)
  passed, including desktop and mobile browser checks. An earlier local
  test caught five new units with missing subsystem assignments. These
  are now grouped. All ten PS1 analysis and correspondence tests passed.
  The stock behavior comparison passed 3,332 paired
  inventory and 65,536 paired animation cases. Bounded instruction
  probes and synthetic services cannot establish full-system timing.
* **Source quality.** GCC 14.2.0 and the same audit flags as intake
  covered 1,236 units. The first exact dispatcher exposed eight new
  object shape disagreements. The final audit introduces none,
  retaining 118 coarse signature review groups and reducing object
  groups requiring review from 57 to 56. Register constraints rose
  from 67 functions and 57,828 bytes to 90 and 86,740. Host syntax
  rejections went from 19 to 18 at 32 bits and from 902 to 941 at
  64 bits. Address casts and original 32-bit layouts remain portability
  costs. The [receipts](../../../../tracker/records/evidence.json) separate
  these checks from target builds and older PS1 evidence.

## Why stop here and where to start Omega XI

The [scoped audit](../../../../tools/gap_audit.py) partitions the remaining
146,756 bytes. Only 844 fall in its anchored category without another
flag. Even a complete sweep of those plus all 5,716 library-review
bytes would leave 18,412 bytes to 85%. Another 34,000 require contract
review, 43,272 are on explicit hold, 25,532 need entry evidence and
10,972 need flow review. The rest includes SDK, assembly, reservations,
shared and unowned ranges. These are disjoint planning categories.
They make no prediction about what will compile.

**Omega XI should reconstruct the lifetime of a controller across a
frame, menu isolation and stage transition.** Start from the [two
callback schedules](omega10-isolation.md). Determine when the VI
thread can publish a release relative to drain and inventory entry.
Log controller generations and the membership of every list, including
saved lists. Follow a reachable quit through the next sweep. Test
the two clone sites in 8002BADC (9,520 bytes) with chip damage and
exact depletion. Track actors independently at 80036964 and 800304C0.
In parallel, follow the [existing dispatch investigation](https://github.com/smeagol44/MKMSZ-Decomp/pull/136)
through replacement and restart at 80028F3C (8,480 bytes). A range
proof has to hold at the jump. No single observation licenses all
these functions. These investigations have a better chance of opening
multiple large routines than more unconstrained compiler permutations.
