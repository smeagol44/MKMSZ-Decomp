# Omega XIV · Road to 90%

[PR #164](https://github.com/smeagol44/MKMSZ-Decomp/pull/164) adds **one
verified match, 644 bytes** to merged [Atlas I](../../atlas/atlas1.md)
at `63692ca9ecd1e2cd14746da1fa82d82fb6ac71b5`. The proposal is
**8,604 bytes short of 90%**. The 9,520-byte collision core stays in
assembly. Its C trial now reproduces most of the three-target geometry
one word early and passes the expanded bounded replay.

[Technical handoff](../../../omega-handoff.md) · [Continuation](continuation.md)
· [Ice Clone](ice.md) · [Collision](omega14-collision.md)
· [AI queries](queries.md) · [Actor demand](omega14-actors.md)

## Accounting

| Measure | Merged Atlas I | Proposed |
| --- | ---: | ---: |
| Exact / maintained C functions | 2,253 / 2,253 | 2,254 / 2,254 |
| Matching bytes of 811,908 | 721,472 | 722,116 |
| Coverage | 88.8613% | 88.9406% |
| Remaining to 730,720 aligned bytes | 9,248 | 8,604 |
| Descriptive names | 1,070 | 1,070 |
| Established / partial / unclassified | 1,124 / 276 / 853 | 1,126 / 276 / 852 |
| Established / partial / unclassified bytes | 354,556 / 87,212 / 279,704 | 355,416 / 87,212 / 279,488 |

The denominator, SDK treatment and scoped identity rules are unchanged.
No row was withdrawn. The existing wrapper 8002BA04 gained a classification,
and the new Ice Clone match carries its own evidence. Type, field and
signature records now total 93, 440 and 235. Tracker history, census,
digest manifest, register inventory and both graphics reflect the
promotion. The disjoint gap audit assigns 38,080 bytes to holds.
The 64 anchored and 6,180 contract-review bytes together would still
fall short even if every candidate survived review.

## Decisions for Mark

1. **Review the three guest stores individually.** Global 80059D6C
   now links exactly using an aligned bottom/right local pair. Inspect
   [the bounds and access evidence](ice.md) and
   [the C body](../../../../src/n64/resident/combat/ice_clone_contact.c).
   Stores at 80059F8C, 80059F94 and 80059F98 publish +680, +688
   and +684 in that order. The consumer receives the current controller
   after allocation. No added capacity guard, initialization or null
   check changes the game. Reject the promotion if an access fails
   independent review. Retain the numeric entry for existing callers.
2. **Treat query mode as observable.** The [Sigma](../../sigma/sigma.md)
   census led to all three real AI entries. A controlled kind-12
   target in action 0x1E gave result 4000 while creating a particle
   emitter and requesting sound. Its opponent supplies position at
   emitter entry. Later particles sample facing through the inherited
   hero actor. The [13 cases](queries.md) distinguish these sources.
3. **Keep collision excluded.** [The new draft](omega14-collision.md)
   has 103 aligned edits, down from 178. Positional differences rose
   from 1,618 to 1,995. The two shifted matching intervals, 108 ordered
   calls and successful fixtures carry zero credit. Preserve both
   effect tails, including the delay-slot store. No overlay address
   generalization follows from these tests.
4. **Keep the other exact trials excluded.** [Four trials](omega14-actors.md)
   totaling 6,420 bytes still match separately. A forced empty pop
   can detach a linked suffix even when a command returns normally.
   The delayed gate can receive a recycled helper. The two monk
   cleanup paths also need valid resource IDs. The volatile read
   variants change the emitted code. Partner reloads at 80044CB4
   and 80047E10 remain unproved across waits. No change to other
   allocator, selector or controller holds is proposed.

The memory and scheduling probes run isolated original instructions
with explicit inputs and service substitutions. They establish neither
a normal route to exhaustion nor the console's response to low accesses.
No full-system or hardware timing claim is made. PS1 comparisons remain
separate. No ROM, disassembly dump, disc or asset is included.

## Verification record

The production checkpoint is
[`624428891579c46507dd10f9f3345cdb15565f21`](https://github.com/smeagol44/MKMSZ-Decomp/commit/624428891579c46507dd10f9f3345cdb15565f21),
tree `54ba9c6a7bbcaf81f63597d502ff5d362182a4c8`.
The later changes cover excluded experiments, research probes,
inventory references, tracker receipts and documentation.
No subsequent production input changed.

* Fresh intake and proposed assembly, mixed and external-SDK ROMs
  each compared equal to the clean USA Rev. 0 image, 16,777,216 bytes.
  SHA-256 `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
  The two independent linked reports agreed in each tree. Intake report
  SHA-256 `9ba0f33774f8a6fde876f1f6f3d4167fa0545863be8bbe5113450a816f3b4240`.
  Proposed report SHA-256
  `fabdb7ad9472ce0cce2634c8ad904e419bdf6503a522903cff76fe10ef766d83`.
  The growth validator retained all 2,253 rows and added 0.0793
  percentage points. The comparison uses the fresh Atlas intake.
* All 204 contiguous GCC groups matched. Census, digests, dashboard,
  scoped source layout, labels and selector checks passed. The regenerated
  switch ledger agrees. The scan still flags one item for review.
  The source tree contains 1,239 translation units, six multi-scope.
  Fixed register or other recorded constraints cover 116 functions
  and 119,432 bytes.
* All 34 target-access units and 22 probes passed. The new body passed
  16 overlap fixtures and scheduler controls through contact, late
  contact, expiry and defeat. The collision probes include 400 synthetic
  geometry queries, four non-query comparisons, five projectiles, ten
  conditional Fire traces and five command sequences. Both collision
  directions and the 13 AI fixtures passed on stock and the revised trial.
  The eight actor-demand cases, 12 stage ownership slices and 26 partner
  reload controls passed. Counts across overlapping harnesses are not added.
* Local media-free suite at the production tree passed 377 tests, zero
  failures, errors or skips. [GitHub verification](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50943532948)
  passed at the same revision. Seven PS1 tests and the Lua controller
  pool fixture passed. The Sigma checks, 318 linked C comparisons, 20
  scripted rewards, 3,332 paired inventory cases and 65,536 animation
  period cases passed. Additional checks covered 321 manager traces,
  274 batch traces, 192 calls with native resource operations, 320 actor
  boundary cases and 768 paired text cases. The text fixture still
  has 384 distinct outcomes across platforms.
* Tracker validation and the static preview build passed with the
  closing receipts, as did all 18 tracker tests. The published tracker
  follows merged main. The PR preview reports proposed changes only.

### Quality and portability

Using GCC 14.2.0 and pycparser 3.00 on Linux x86-64, the paired source
audit retained 99 signature groups, 54 object groups, 22 unresolved
object names, seven duplicate groups, 124 nonliteral shifts, 18 bit
fields and 97 possible KSEG constants. No new declaration conflict
appeared. The 32-bit host check still rejects 18 units. The 64-bit
check rejects 943, up from 942. The Ice Clone unit includes the existing
actor and controller size assertions, both of which fail with 64-bit
pointers. Pointer-to-integer sites rise from 879 to 884 and the reverse
from 881 to 884. Do not remove those target layout assertions.

### Parallel work

[Opus's Sigma II](https://github.com/smeagol44/MKMSZ-Decomp/pull/165)
at `769bf61` explicitly reserves the collision core, wrapper and Ice Clone
contact for XIV. No production source path overlaps. A private comparison
exposed an unresolved reference in the **excluded** strike trial following
the rename of 8004E3F0. Its experiment-local linker map now supplies
that address for the old reference. On both symbol sets the Ice Clone
body matched, the collision text compared byte for byte between trials,
and the query and contact probes passed. The combined branches still need full verification.

Merge previews against that Sigma II head flagged the README paragraph
and semantic history. Preserve both campaigns when integrating. Recompute
the later semantic checkpoint against the combined ledger and regenerate
the graphics and receipts for the integrated tree. Never add two branch
snapshots together. [Delta VII](https://github.com/smeagol44/MKMSZ-Decomp/pull/166)
at `fb59fbf` had no textual conflict. Neither branch was changed.

## Reproduction

Use the [pinned environment](../../../targets.md), first on
`63692ca` and then on this PR in separate worktrees. At intake omit
PREVIOUS and AUDIT_BASE. Retain the resulting functions-O2.json and
source-audit.json outside both output directories. Use the full local
media only in the private checks. See the linked investigations above
for the individual trial and fixture commands.

```sh
make n64-check ROM="$ROM" ULTRA="$ULTRA" PREVIOUS="$INTAKE"
make asm ROM="$ROM"
python3 tools/verify_growth.py "$INTAKE"
python3 tools/selector_contract.py "$ROM"
python3 tools/switch_data.py "$ROM" | cmp - config/switches.tsv
python3 tools/switch_scan.py "$ROM"
python3 tools/gap_audit.py "$ROM" --goal 90
python3 tools/coverage_map.py "$ROM"
python3 tools/units.py
python3 tools/progress.py --census
make quality AUDIT_BASE="$INTAKE_AUDIT"
make target-access ROM="$ROM" PS1="$PS1_ZIP"
python3 tools/sigma_engine.py "$ROM" "$PS1_ZIP" --part all
python3 tools/run_trace.py contact_commands "$ROM" --compare
python3 tools/run_trace.py script_contracts "$ROM"
python3 tools/compare_c.py "$ROM"
python3 tools/run_trace.py special "$ROM"
python3 tools/run_trace.py pickups "$ROM" "$PS1_ZIP"
python3 tools/port_checks.py "$ROM" "$PS1_ZIP"
make behavior ROM="$ROM" PS1="$PS1_ZIP"
make ps1-test
lua5.4 tests/bizhawk/controller_pool_test.lua
make test
python3 tools/source_tree.py
python3 tools/semantics.py
python3 tools/progress_dashboard.py --check
python3 tools/tracker_data.py --check
PYTHONPATH=tools python3 -m unittest discover -s tests -p 'test_tracker*.py' -v
python3 tools/tracker_data.py
```
