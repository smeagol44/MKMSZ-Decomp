# Omega VI · Which N64 gaps can support the next campaign?

At merged `c4710c7` (Omega V), **1,960 exact functions, 567,004 / 811,908
bytes, 69.8360%**. The first whole instruction at or above 80% is at
649,528 bytes, a gap of **82,524**. This investigation adds **zero**
verified bytes. It changes no implementation, ownership or hold.

Start with actor update and its callees. In parallel, investigate allocation
lifetimes and indirect entry points. Even perfect conversion of the two
groups with matched callers below falls 4,240 bytes short. A plan based
solely on compiling better versions of those drafts cannot reach 80%.

## Reproduce the inventory

Use the [research setup](../../../../README.md) and the clean USA Rev. 0 input.
Run after any concurrent builds in this directory have finished. The audit
regenerates the census, checks it against the committed snapshot, and reads
the manifest. Independently verify the manifest with the [normal builds](../../../targets.md).

```sh
python3 tools/gap_audit.py "$ROM"
PYTHONPATH=tools python3 -m unittest discover -s tests -p test_gap_audit.py
python3 tools/clone_stores.py "$ROM"
PYTHONPATH=tools python3 - <<'PY'
from clone_stores import CASES
from layout import rows
hits = {(r["scope"], int(r["call"], 16)): (int(r["site"], 16), int(r["offset"]))
        for r in rows("build/clone-uses.tsv") if r["result"] == "store"}
assert all(hits.get((c.scope, c.site)) == c.stores[0][:2] for c in CASES)
PY
```

`build/remaining.tsv` lists 448 scoped roots with exclusively owned
residual bytes. Each mapped word is counted once, using the overlay name
as well as the address. Gaps or overlaps in the ownership partition fail
the run. The local queue implementation at 8008ECA0 already contributes
36 exact bytes and gets no extra SDK credit.

| Review group | Roots | Exclusive bytes | Evidence still needed |
|---|---:|---:|---|
| anchored | 26 | 18,972 | Confirm ABI, behavior and compiler output |
| contract-review | 46 | 59,312 | Also inspect direct allocator, selector or sound calls |
| conditional | 14 | 12,744 | Verify at least one proposed caller first |
| entry-review | 192 | 54,876 | Independent entry or callback evidence |
| flow-review | 37 | 22,408 | Resolve open transfers or shared bodies |
| extent-review | 1 | 108 | Reconcile range and ownership |
| hold | 106 | 41,276 | See scoped notes and prior decisions |
| reserved | 2 | 3,936 | Coordinate 80025ED4 and 80056A8C through [#68](https://github.com/smeagol44/MKMSZ-Decomp/issues/68) |
| library-review | 24 | 7,432 | Check provenance of otherwise anchored resident entries from 80088D00 onward |

The rest of the 244,904 outstanding bytes are 648 in maintained assembly
fallbacks, 19,820 external SDK, 424 startup/context assembly, 380 shared
and 2,568 unowned. Group precedence matters. The manually curated [notes](../../../../tools/gap_audit.py)
take priority over flow, extents and entry screening. Library review is a
conservative address filter, applied after entry screening. The notes are
non-exhaustive. Existing restrictions always apply, including when a row
has no annotation. The project has no automated semantic clearance step.

For the first two groups the census reports a contiguous exclusive range
without open edges and at least one call, process registration or constant
restart from a matched function. Inspect the listed sites. They support
entry, without proving reachability, a prototype or every path through the
body. The conditional group uses only one further step from these callers.
It cannot bootstrap a cycle. Combining all three gives **91,028 bytes**
and leaves only 8,504 bytes to absorb failures.

## What changes the estimate?

`build/clone-uses.tsv` examines 131 direct calls to 8002830C in the
residual inventory. Starting after the call's own delay slot, follow v0
and simple addu/or copies with zero for up to 16 instructions within one
contiguous body. Stop at an overwrite of the last copy, an unhandled use
or control transfer, including at most its unconditional delay slot.
The screen found 42 first stores (13 in delay slots), 41 control stops,
41 overwrites and seven other uses. It misses indirect calls, later uses
through memory and paths beyond a branch. An absence of hits proves
nothing about safety.

The first store PC and offset agree with all eight existing bounded
[execution probes](../../../../tools/clone_stores.py). The other 34 sites are
static leads. Neither result establishes live pool exhaustion, a hardware
hang or a defined C access on failure. Keep the [allocation holds](../../tasks/task13.md)
and [Bridge pilot](https://github.com/smeagol44/MKMSZ-Decomp/pull/89)
outside coverage. Establish available slots at each executing allocation,
including after yields, or retain assembly.

Those 42 sites span 30 roots (35,936 bytes). Six already have holds, seven
need entry review, 16 are in contract review (13,556 bytes) and one is
conditional (1,484). Excluding just the last two sets from the 91,028
leaves **75,988**, still **6,536 short** before any compiler losses. The
conditional Prison 802F0754 also depends on flagged 802F0D84. This is a
sensitivity check, not a success forecast. No historical or pilot sizes
should be added to this inventory.

## What can be reused?

* After removing current matches, 519 [Task 6](../../../../experiments/task6_baseline.tsv)
  entries remain. The [Task 8A unlinked](../../../../experiments/task8a_unlinked.tsv)
  list still has 69, of which 63 have no edit distance. These overlapping
  historical lists contain tool outcomes, not independent evidence. The
  old profiles and costs in `remaining.tsv` are hints for new trials.
* Temple 802ECEEC is already matched. Rechecking the other 84 historically
  held rewrites (1,164 bytes) gives 38 missing both entry and successor
  leads, 36 missing only an entry lead, seven missing only a successor
  anchor and one missing an entry lead and a single terminal return.
  `build/prior-boundaries.tsv` shows why the last two (80017F54 and
  8007FF04) reach manual review. Their neighbors support the extents,
  but neither has a direct external transfer, non-switch pointer or
  recognized callback store. Keep both held, along with the
  [five WESS comparisons](https://github.com/smeagol44/MKMSZ-Decomp/pull/22).
  The audit reruns boundary checks, not the old compiler sweep.
* Replaying three [Task 12](../../tasks/task12.md) drafts reproduced all **3,044**
  bytes. Global 80044CB4 (728) and 80047E10 (876) still have the
  post-clone store. Fire 802EEF98 also has a sound initialization
  question. Its 1,440-byte trial includes a 24-byte detached tail at
  802EF520. Only 1,416 bytes belong to its exclusive census range.
  [Task 14](../../tasks/task14.md) remains 81 differing words out of 807 at the
  right size with the debug profile. Leave ownership unchanged.

```sh
d=experiments/task12
python3 tools/workbench.py --rom "$ROM" check global 80044CB4 80044F8C "$d/global_80044CB4.c"
python3 tools/workbench.py --rom "$ROM" check global 80047E10 8004817C "$d/global_80047E10.c"
python3 tools/workbench.py --rom "$ROM" check overlay_fire 802EEF98 802EF538 \
  "$d/overlay_fire_802EEF98.c" --ld "$d/overlay_fire_802EEF98.ld"
# Expected mismatch
python3 tools/workbench.py --rom "$ROM" check global 80025ED4 80026B70 \
  experiments/task14/global_80025ED4.c --debug --ld experiments/task14/links.ld
```

## Order of work

1. **Recover a caller with useful dependents.** In [actor update](../../../../src/n64/resident/render/actor_update.c)
   inspect 80018524 → 80019C24 (1,932). Verify argument use, field
   widths and side effects before extending the call chain to 8001ACF4,
   8001B1CC and 8001A3B0. Together these four represent 4,656 possible
   bytes. Compare the neighboring call at 800184F0 → 80018CBC (1,112).
   Independent alternatives are 80019200 → 80019228 (2,556) in
   [scene setup](../../../../src/n64/resident/render/scene_model.c) and 80009604 → 80009DAC (528).
   The latter's historical ten edits need a fresh linked comparison.
2. **Separate compiler failures from missing contracts.** Reproduce the
   original translation unit, compiler flags, BSS and vector placement
   before changing expressions. Compare all neighboring outputs. Check
   branch destinations and delay slots explicitly. The maintained
   8006A594 emits 516 bytes with two words exchanged around an argument
   setup and branch slot. Actor list insertion emits 88 of 132 bytes.
   Both stay in assembly. Trace incoming register reads across callers
   before declaring a parameter. The 6,664-byte 8005BFB0 still needs
   incoming fp evidence. Keep 80080ADC and 80082B7C (1,232 combined)
   held for shift counts. Never infer host-safe types from an o32 match.
3. **Investigate shared blockers in parallel.** Review lifetime and failure
   paths in 80012E04 (5,328), 80036964 (3,760), Earth 802EDF50 (3,368)
   and Water 802EFD78 (3,340). Include selector widths and sound bytes
   where flagged. Even the large collision routine 8002BADC (9,520)
   stays held despite two confirmed store sites.
4. **Keep [Omega V](../05/omega5.md) as a behavior check.** Six matched restart
   sites support 80028F3C (8,480), but leave the [unguarded array](../../tasks/task10-switches.md)
   at 80028FA4 unresolved. The animation advance at 800304C0 (2,520)
   has 272 matched references and one open edge. Resolve that transfer
   before fixing an extent. Preserve timed pose and reach independently
   of draw cadence. PS1 observations can suggest tests, never an N64
   address, layout or bound.

Re-run the census after each accepted change and retire annotations only
with evidence. Each promotion still needs independent entry and extent
support, ABI and semantic review, exact linked bytes, previous report
and digest preservation, and the three stock comparisons. Follow the
[current approach](../../../current-approach.md) for cross-platform evidence.
