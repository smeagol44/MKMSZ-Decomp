# Omega XI · Engine contracts

[Integration PR #151](https://github.com/smeagol44/MKMSZ-Decomp/pull/151)
starts from merged `3c0686b` through #150. The central result is that
capacity depends on **which job is about to run**. Loader exit guarantees
the one controller needed by Fire's award parent. An adjacent process
needs three. Conditional re-entry runs show that all three can be absent
even though Fire enters gameplay. No gameplay fix is included.

For an original-ROM test, start with the [BizHawk script](../../../../tools/bizhawk/controller_pool.lua)
and [playing guide](omega11-bizhawk.md). The ordinary inventory split is
reproducible. A nested pause leaving jobs stranded remains unconfirmed
with ordinary inputs.

## Accounted progress

| Measure | Intake | Proposal | Change |
|---|---:|---:|---:|
| Exact C functions | 2,184 | 2,203 | +19 |
| Exact bytes of 811,908 | 665,152 | 672,716 | +7,564 |
| Matching coverage | 81.9246% | 82.8562% | +0.9316 pp |
| Descriptive names | 824 | 870 | +46 |
| Established | 742 | 783 | +41 |
| Partial | 169 | 185 | +16 |
| Unclassified | 1,273 | 1,235 | −38 |
| Established bytes | 235,664 | 250,756 | +15,092 |
| Partial bytes | 58,048 | 60,168 | +2,120 |
| Types / fields / signatures | 58 / 273 / 75 | 66 / 309 / 102 | +71 facts |

The [manifest](../../../../config/functions.tsv) retains all prior rows in order.
[Reviewed migrations](../../../../config/semantic-renames.tsv) change 35 existing
names covering 8,836 bytes. Eleven additions have descriptive names.
All new names are independent descriptions. The [semantic evidence](../../../../config/semantics)
covers 39 earlier entries (9,808 bytes) and all 19 additions. Of these
58 entries, 40 moved from no classification to established, 17 to partial
and the owner at 8005EDF4 from partial to established. The 17,372 bytes
of semantic work overlap matching bytes. They earn no additional coverage.

| New work by scoped address | Exact entries | Matching bytes | Established / partial |
|---|---:|---:|---:|
| [Global 8000C6D8 and eleven decisions](omega11-decisions.md) | 12 | 1,172 | 1 / 11 |
| [Global 8003C5CC and 8003A2E4](omega11-process.md) | 2 | 280 | 1 / 1 |
| [Global 80063080](omega11-actors.md) | 1 | 776 | 0 / 1 |
| [Fire 802EE210](omega11-fire.md) | 1 | 316 | 1 / 0 |
| [Temple 802EDA3C](omega11-temple.md) | 1 | 880 | 1 / 0 |
| [Water 802EF784](omega11-water.md) | 1 | 1,524 | 1 / 0 |
| [Prison 802EE320](omega11-lifts.md) | 1 | 2,616 | 1 / 0 |
| **Total** | **19** | **7,564** | **6 / 13** |

The 44-byte accessory switch vector is separately relocated data. SDK,
context assembly, research comparisons and other platforms receive no
additional credit. The [tracker history](../../../progress-history.tsv) uses
the unchanged CPU denominator. All 25 pickup entries remain exact.
The separate Opus assignment at global 80028F3C was left untouched.

## What can actually go missing?

[The population report](omega11-lifetime.md) gives the commands, core
identity, roster, input order, controls and limits. Trade a single
“controller count” for three checks. Follow the active chain, follow
the free chain and account for every other slot exactly once. The engine
counter includes detached jobs. Its normal relationship to the free
count can hold even after a bad transition.

* **Ordinary input.** In fresh Mupen64Plus-Next runs the inventory
  parked 22 Temple jobs, 47 Water jobs and up to 31 Earth jobs, including
  seven pending handlers. The Water roster includes the player, HUD,
  opponent management, movers, pickups, hazards and effects. They should
  rejoin on close. Normal quit left two title jobs and 63 free slots.
  The 96 additional Water/Earth resumes included 13 inventory openings
  with the release handler parked. None left the game in play with those
  jobs missing. A separate BizHawk Ares64 run reproduced Water's split
  and rejoin. Its 96 continuous input blocks included 84 resumes and 12
  inventory openings, again with no sampled play or pause retaining the
  saved head. These schedules cannot give a probability of occurrence.
* **Conditional instruction order.** The [702 placement tests](omega11-lifetime.md#where-the-release-changes-the-result)
  use copies of ordinary Water and Earth samples. After the cursor load
  at 80013198 and before the Start load at 80014FE8, a supplied callback
  leaves inventory isolated with release 11 pending. Both traces contain
  266 instruction hooks in this interval. The callback has to see the
  newer mapped input. No real-time interrupt or SI completion was forced
  in these two stock runs. The representative conditional CPU replays
  then reach the nested quit with 47 and 31 real jobs stranded.
* **Conditional full system.** Six separate runs supply scheduler mode
  and a pending release in disposable RAM after normal inventory entry.
  The engine then executes pause, quit, title and stage loading. Neither
  title nor the tested next stage restores capacity. With 47 missing,
  Water has 17 active and one free, remains in mode 06 and ignores the
  tested movement and pause inputs. A new player controller refers to
  the same actor address as the old one. Actor reset and controller
  recovery are separate operations. In Fire, 28 missing still allow
  all three platform targets. With 29, 30 or 31 missing, one, two or
  three targets respectively fail to appear. Movement and pause work.
  A later inventory cycle overwrites the saved roots without finding
  the old jobs. The probes do not establish what an ordinary player
  would see upon reaching a particular affected switch.

## Recovery decisions

* **Prove the shortest necessary lifetime.** Fire's successful launch
  prefix and the free-list push at loader exit resolve the old 802EE210
  hold. Water's initial display delay bounds other work at 29 actors
  before the spiral allocation. The Prison sign argument covers up to
  27 actors through the final request. A cold texture allocation, the
  order of first claims and a retained owner address are different
  cases. The lift can copy an old presentation slice after a reset.
  A slot's address alone cannot prove live ownership. The [Prison
  tests](omega11-lifts.md) check six launch prefixes, five texture
  pressure cases and eleven movements. Temple's later request has a
  separate startup argument. Its laugh selector is at 8009A8A4 after
  signed displacement, correcting the Wiki reading locally.
* **Follow the scheduler through replacement.** The [actor study](omega11-actors.md)
  checks 732 direct clone sites, including 13 dynamic class sources.
  A class-4 placeholder exits before the next poll on the identified
  routes. The exact three-class poll retains its incoming s4 and stays
  partial because no ordinary launch is known. Earth rope replacement
  can temporarily require a second free actor. Effect followers can
  retain stale handles after their owner exits. The [shared facts](../../../../config/contracts)
  include the effect slice, actor and controller views, geometry lists,
  Water model, lift rows, sign slots and particle descriptors.
* **Distinguish an entry from a use.** N64 and PS1 neighborhoods
  corroborate the eleven decisions and the final historical three-word
  boundary at 8003A2E4. Signed predicate tests and descriptor checks
  establish operations without asserting active callers. In contrast,
  twelve stock lists and fourteen indirect choices link armed-grunt
  aim to four restart routes, exercised in 864 controlled cases.
* **Maintain target-specific contracts.** [The accessory probe](omega11-process.md)
  parks SP in arena space without reserving it. Both wrapper frames,
  the parked word, the recursion and the two stack changes matter.
  [Fixed-register constraints](../../../register-constraints.md) now cover 96
  functions and 93,120 bytes. This is pinned-compiler code. Moving it
  to another ABI needs an explicit stack model.

## Collision and retained holds

The [8002BADC comparison](omega11-collision.md) is a linked, excluded C
model of both directions. It emits 9,140 bytes against 9,520 with 801
aligned edits and a different frame. All 108 direct call targets occur
in order. Observed agreement includes five Ice Blast routes, ten
higher-tier pressure runs to their stopping points and 260 synthetic
opponent queries comparing both results and six geometry ranges.
Agreement on these observations cannot establish equivalence or safe
allocation. **Zero bytes of this routine are counted.**

Fire's 3,350 XP cap allows Ice Blast at the tested gate but excludes
tier-eight Freeze on Contact. Ice Blast briefly tags the player itself
before a projectile owns the tag. Its contact requests eight particle
attempts. A separate, deliberately installed higher-tier action reaches
the five-attempt site. In six of ten controlled cases all 65 controllers
were occupied at the fifteenth request with 29 actors still free. The
test stops before the dependent store. This is a controller limit in a
supplied setup, with no observed normal-game failure.

Three exact stand-alone [trials](../../../../experiments/omega11) remain outside
the build. The 580-byte afterimage may require a seventh actor, the
912-byte burst writes through the successor even when no child was
created, and Fire 802EDCE0 can lack platform targets. The latter matches
1,328 bytes including a 36-byte epilogue. [Trial accounting](../../../../tracker/records/trials.json)
uses 1,292 exclusive flow bytes. The [Wind edge and resident palette
tests](omega11-holds.md) and Water 802EFD78 likewise provide reasons
to retain assembly. No defensive checks, modified waits, synthetic
reserves or speculative initializers entered the game.

## Verification and provenance

The checkpoint for production and the [tracker receipts](../../../../tracker/records/evidence.json)
is [0e845e4](https://github.com/smeagol44/MKMSZ-Decomp/commit/0e845e47d68b89c5f501b095eaf42e88b9cb54a8),
tree `7a4874fa22bedd172e14718d68456f964f97abcb`. The private verification
checkout has that tree. Subsequent commits extend isolated probes, reports
and tracker evidence only. No source, manifest, compiler profile, pinned
digest or ROM production input changed after the checkpoint.

* **All three images match.** Assembly, mixed and external SDK each compare
  byte for byte to the 16 MiB USA Rev 0 image. SHA-256 is
  `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
  The mixed and external compiler reports are identical at SHA-256
  `cfe65a8b0757c6481936adbb214f2122da61fe159c410bd40aef2e2e7d6f0468`.
  The external build used ultralib `e24c836`. Both the 2,184-entry intake
  and pinned 1,960-entry Omega VI baseline survive the cumulative growth
  checks. The census, switch data, 39-vector scan, subsystem assignments,
  constraints, digests, dashboard and tracker checks passed.
* **Regression tests.** All 237 tests passed locally and in the
  [media-free job](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50707380801).
  The [tracker workflow](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50707380679)
  also passed, including desktop and mobile checks. All ten PS1 analysis
  and correspondence tests passed. The paired behavior suite passed
  3,332 inventory and 65,536 animation period cases with the unpacked
  PS1 ZIP, SHA-256
  `932790e05011acd0560ac490fa6a6930d17e6781d09e2965beb672a6bab576b2`.
  This campaign made no new disc-rebuild claim. The emulator routes,
  synthetic Lua tests, Ares64 host checks and target probes are separate
  from those test counts. Console hardware and EmuHawk's GUI remain untested.
* **Source audit.** GCC 14.2.0 and pycparser 3.00 reviewed 1,244 units.
  A first pass found conflicting array views for the Prison sign table.
  The checked common layout retains both address calculations. The final
  comparison against intake adds no signature or object disagreements.
  Signature groups fell from 118 to 115. Object groups needing review
  remain at 56, with 22 unresolved names. Host syntax rejections remained
  at 18 for 32 bits and increased from 941 to 949 for 64 bits. Strict
  alignment warnings increased from 393 to 402 sites for 32 bits.
  Original address casts and o32 layout constraints remain portability
  costs. An early manifest insertion also tripped preservation preflight.
  Appending the Water entry after the prior prefix fixed it without
  changing the validator.

Rebuild intake in a separate checkout using [the documented inputs](../../../targets.md).
Keep its mixed compiler report (SHA-256
`401f137cccb04b896b55549ebf33969f8e64f08748192efb73243402080b756f`)
and source audit outside the build directories. Use the pinned report
from `c4710c7` for the second comparison. Each linked study gives the
commands for its own evidence, including the [optional emulator
dependencies](omega11-lifetime.md#three-different-tests). The historical
Midway archives were unnecessary for the new admissions. No original
archive contents, game data, RAM snapshots or private dumps are included.

```sh
make n64-check ROM="$ROM" ULTRA="$ULTRA" PREVIOUS="$INTAKE"
python3 tools/verify_growth.py "$OMEGA6_REPORT" --omega6
python3 tools/switch_data.py "$ROM" | cmp - config/switches.tsv
python3 tools/switch_scan.py "$ROM"
python3 tools/gap_audit.py "$ROM"
python3 tools/coverage_map.py "$ROM"
make quality AUDIT_BASE="$INTAKE_AUDIT"
make behavior ROM="$ROM" PS1="$PS1_ZIP"
make ps1-test
make test
lua5.4 tests/bizhawk/controller_pool_test.lua
python3 tools/progress_dashboard.py --check
python3 tools/semantics.py
python3 tools/tracker_data.py --check
PYTHONPATH=tools python3 -m unittest discover -s tests -p 'test_tracker*.py' -v
python3 tools/tracker_data.py
```

## Where to start Omega XII

The first word-aligned 85% target is 690,124 bytes, **17,408 more**.
The [scoped audit](../../../../tools/gap_audit.py) leaves only 64 bytes in its
plain anchored category, both interrupt helpers. Another 22,812 bytes
have supported entries with contract questions. A further 53,696 bytes
are in annotated holds. The categories are research leads, not projected
gains. Repeating whole-game compiler searches with the same assumptions
would leave the decisive questions open.

1. **Follow a strike from a legal move into both pools.** Use the
   [collision controls](omega11-collision.md) as differential tests.
   Find a late-stage opponent and power combination that can exercise
   the five-attempt site through the actual recognizer. Record the action,
   contacts, emission count and release order. Extend the C comparison
   by aligning the two geometry passes at the transform calls and checking
   guard, damage and reaction paths independently. Even a perfect match
   still needs the two unchecked clone contracts.
2. **Scope another startup proof.** Global 80039564 accounts for 3,456
   exclusive bytes. The 20 particle descriptors, signed lifetime callback
   and Water startup budget now give it a concrete starting point.
   Bound the other launch sites through the first wait and account for
   later ownership changes. Keep the nearby Earth and Fortress work
   separate until the same guarantees can be established for their data.
3. **Resolve timing with a trace.** Use the [BizHawk protocol](omega11-bizhawk.md)
   for a positive input example and the two loads above for instruction
   tracing. Relate the interrupted thread, SI completion and callback to
   the frame drain. Another collection of negative frame-end samples alone
   cannot decide reachability. See the [handoff](../../../omega-handoff.md) for
   the restart checklist and review dependencies.
