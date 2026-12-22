# Omega XIV · Road to 90%

[PR #164](https://github.com/smeagol44/MKMSZ-Decomp/pull/164) added **one
verified match, 644 bytes** over [the baseline](https://github.com/smeagol44/MKMSZ-Decomp/commit/0339c7979d6402b113c4c2e201b3fbb4d1047416),
including [Sigma II](../../sigma/sigma2.md) and [Delta VII](../../delta/delta7.md).
The merged result is **8,604 bytes short of 90%**. The 9,520-byte collision core stays in
assembly. Its C trial now reproduces most of the three-target geometry
one word early and passes the expanded bounded replay.

[Technical handoff](../../../omega-handoff.md) · [Continuation](continuation.md)
· [Ice Clone](ice.md) · [Collision](omega14-collision.md)
· [AI queries](queries.md) · [Actor demand](omega14-actors.md)

## Accounting

The original [Atlas I](../../atlas/atlas1.md) intake at `63692ca` had
the same matching totals as `0339c79`. The semantic columns below use
the merged Sigma II ledger. The earlier XIV totals are preserved in
[the pre-integration report](https://github.com/smeagol44/MKMSZ-Decomp/blob/74453eae337b23bc4215bde6867e6b8e7dcb62aa/docs/campaigns/omega/14/omega14.md).

| Measure | Main at 0339c79 | Merged at 9e1fcae |
| --- | ---: | ---: |
| Exact / maintained C functions | 2,253 / 2,253 | 2,254 / 2,254 |
| Matching bytes of 811,908 | 721,472 | 722,116 |
| Coverage | 88.8613% | 88.9406% |
| Remaining to 730,720 aligned bytes | 9,248 | 8,604 |
| Descriptive names | 1,267 | 1,267 |
| Established / partial / unclassified | 1,657 / 255 / 341 | 1,659 / 255 / 340 |
| Established / partial / unclassified bytes | 473,584 / 84,656 / 163,232 | 474,444 / 84,656 / 163,016 |

The denominator, SDK treatment and scoped identity rules are unchanged.
No row was withdrawn. The existing wrapper 8002BA04 gained a classification,
and the new Ice Clone match carries its own evidence. Type, field and
signature records now total 94, 450 and 261. Tracker history, census,
digest manifest, register inventory and both graphics reflect the
promotion. The disjoint gap audit assigns 38,080 bytes to holds.
The 64 anchored and 6,180 contract-review bytes together would still
fall short even if every candidate survived review.

## Review and acceptance decisions

1. **Ice Clone guest stores.** Global 80059D6C
   now links exactly using an aligned bottom/right local pair. See
   [the bounds and access evidence](ice.md) and
   [the C body](../../../../src/n64/resident/combat/ice_clone_contact.c).
   Stores at 80059F8C, 80059F94 and 80059F98 publish +680, +688
   and +684 in that order. The consumer receives the current controller
   after allocation. No added capacity guard, initialization or null
   check changes the game. [Mark's focused review](https://github.com/smeagol44/MKMSZ-Decomp/pull/164#pullrequestreview-6451730194)
   checked these stores and the bounded allocation controls on `74453ea`.
   The combined tree keeps that C file and its evidence unchanged.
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

The integrated checkpoint is
[`efe0ca19a7d8d6487164b167c5680d5f38017331`](https://github.com/smeagol44/MKMSZ-Decomp/commit/efe0ca19a7d8d6487164b167c5680d5f38017331),
tree `8d392ee6c6405c01f169516479425de2ab59cbf8`. [Merge commit `9e1fcae`](https://github.com/smeagol44/MKMSZ-Decomp/commit/9e1fcae3273cf659a188f0fff0f65b52ead83e5e)
has the identical tree. The later documentation and tracker update
retains the original test revision and observation times.

| Linked report | Exact | Bytes | SHA-256 of functions-O2.json |
| --- | ---: | ---: | --- |
| Retained Atlas I `63692ca` | 2,253 | 721,472 | `9ba0f33774f8a6fde876f1f6f3d4167fa0545863be8bbe5113450a816f3b4240` |
| Retained XIV [`6244288`](https://github.com/smeagol44/MKMSZ-Decomp/commit/624428891579c46507dd10f9f3345cdb15565f21) | 2,254 | 722,116 | `fabdb7ad9472ce0cce2634c8ad904e419bdf6503a522903cff76fe10ef766d83` |
| Fresh main `0339c79` | 2,253 | 721,472 | `f5ec575c24adf05494881d39df48354bd753794687df8f349875c601285f4952` |
| Integrated XIV `efe0ca1` | 2,254 | 722,116 | `50c784fb3e2ed256bb404d29464a5d08c62cfe3622a91c2150db548c6d19d3a5` |

* Fresh `make n64-check` runs on `0339c79` and `efe0ca1` reproduced the
  clean USA Rev. 0 ROM in assembly, mixed and external SDK builds.
  All six 16,777,216-byte images compared equal to stock. SHA-256
  `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
  The mixed and external reports agreed byte for byte in each tree.
* The mixed report at `efe0ca1` starts with all 2,253 rows from
  `0339c79`, unchanged and in order. Its last row is the same 644-byte
  Ice Clone match as at `6244288`. The gain is 0.0793 percentage points.
* Compared with their respective retained reports, fresh main and XIV
  each differ only in 197 names. Every difference agrees with the
  [scoped rename ledger](../../../../config/semantic-renames.tsv).
  All 2,254 previous XIV rows retain scope, extent, compiler, emitted
  size and digest. No earlier match was displaced.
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
* Local `make test` on the combined tree ran 409 tests. **408 passed**,
  with zero failures or errors. One Delta VII test of the Windows
  link without a loader was skipped because MinGW-w64 was unavailable.
  [Media-free CI](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50954667211)
  and [tracker CI](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50954667218)
  passed at `efe0ca1`. Seven PS1 tests and the Lua controller
  pool fixture passed. All 3,053 Sigma II probes and ten dedicated tests
  passed. The Sigma checks, 318 linked C comparisons, 20 scripted
  rewards, 3,332 paired inventory cases and 65,536 animation period
  cases passed. Additional checks covered 321 manager traces, 274
  batch traces, 192 calls with native resource operations, 320 actor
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

### Integration after independent review

[Mark's review](https://github.com/smeagol44/MKMSZ-Decomp/pull/164#pullrequestreview-6451730194)
requested a fresh comparison after #165 landed. Integration used both the reviewed XIV head `74453ea` and merged main `0339c79`
as parents of [efe0ca1](https://github.com/smeagol44/MKMSZ-Decomp/commit/efe0ca19a7d8d6487164b167c5680d5f38017331).
This includes #165 at `a29045a` and #166 at `0339c79`.

* Preserved the Sigma II and Omega XIV entries in the README. Kept
  the Sigma II catalog, documentation and Delta VII receipts. Only
  the new Ice Clone file differs under `src/` from current main.
* Retained the entire merged semantic history through Sigma II, then
  ran `python3 tools/semantics.py --record "Omega XIV strike contact"`
  once on the combined ledger. The resulting fingerprint starts
  `6ef804c8b143`. The matching history keeps its one #164 milestone.
  Regenerated both dashboard graphics, including the renamed tooltips.
* The experiment-local linker mapping for 8004E3F0 resolves the old
  name after Sigma II's rename. The trial remains outside production.
  The target-access suite and both collision directions passed again.
* [Mark independently verified the integrated tree](https://github.com/smeagol44/MKMSZ-Decomp/pull/164#pullrequestreview-6452113568)
  at `efe0ca1` and recommended a merge commit to preserve the production
  and research checkpoints. The merge retained both parents.

## Reproduction

Use the [pinned environment](../../../targets.md), first on
`0339c79` and then `efe0ca1` in separate worktrees. Run `make n64-check`
and `make quality` on main. Use a retained Atlas report there if
available. Save main's functions-O2.json as INTAKE and source-audit.json
as INTAKE_AUDIT outside both build directories. XIV_PRIOR is the
unchanged functions-O2.json from `6244288`, which has the production
inputs reviewed at `74453ea`. The checks below use both prior reports.
Keep the private media and generated reports local. See the linked
investigations above for individual trial and fixture commands.

```sh
make n64-check ROM="$ROM" ULTRA="$ULTRA" PREVIOUS="$XIV_PRIOR"
python3 tools/verify_growth.py "$INTAKE"
sha256sum "$INTAKE" "$XIV_PRIOR" build/functions-O2.json
sha256sum build/asm.z64 build/mixed.z64 build/external.z64
make asm ROM="$ROM"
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
PYTHONPATH=tools python3 tools/sigma2_characters.py "$ROM"
PYTHONPATH=tools python3 -m unittest tests.research.test_sigma2_characters -v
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
