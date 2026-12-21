# Omega XII · Road to 85%

[Integration PR #155](https://github.com/smeagol44/MKMSZ-Decomp/pull/155)
starts at merged `5f16fbce68d084acbcf0b6b9af8ede7d2c2e6339` through
[Omega XI](../11/omega11.md) and [Delta](../../delta/delta-dispatch.md) [II](../../delta/delta2.md)
[III](../../delta/delta3.md). The proposal clears the first word-aligned 85% target
of 690,124 bytes by **14,912 bytes**. The largest addition is the complete
player process. Collision remains in assembly.

**Review priority.** Of the 30 additions, 21 (21,968 bytes) depend on
individual [N64 access contracts](omega12-low-access.md). Without those
additions the arithmetic subtotal is 2,212 functions and 683,068 bytes
(84.13%). This is a sensitivity calculation, not a separately tested
build. Two existing implementations also use the explicit access forms.
The milestone depends on technical review of these changes. The earlier
[Bridge review](https://github.com/smeagol44/MKMSZ-Decomp/pull/89#issuecomment-7837754888)
left acceptance to individual sites.

## Accounting

| Measure | Merged intake | Proposed | Change |
|---|---:|---:|---:|
| Matching functions | 2,203 | 2,233 | +30 |
| Matching bytes of 811,908 | 672,716 | 705,036 | +32,320 |
| Coverage | 82.8562% | 86.8369% | +3.9807 pp |
| Descriptive names | 870 | 900 | +30 |
| Established | 783 | 826 | +43 |
| Partial | 185 | 188 | +3 |
| Unclassified | 1,235 | 1,219 | −16 |
| Established bytes | 250,756 | 275,352 | +24,596 |
| Partial bytes | 60,168 | 72,808 | +12,640 |
| Types / fields / signatures | 66 / 309 / 102 | 74 / 342 / 134 | +73 facts |

| New code, grouped by scope | Count | Bytes | Established / partial |
|---|---:|---:|---:|
| Global [player process](omega12-dispatch.md) | 1 | 8,480 | 0 / 1 |
| Global [combat and Ice Clone](omega12-combat-stores.md) | 4 | 1,864 | 4 / 0 |
| Global [particles](omega12-particles.md), [effects](omega12-effects.md) and [models](omega12-models.md) | 6 | 7,688 | 6 / 0 |
| Global [ramp](omega12-ramp.md), [voice and output](omega12-voice.md), [controller and VI](omega12-pad.md) | 8 | 1,872 | 8 / 0 |
| [Bridge](omega12-contacts.md) | 2 | 2,564 | 1 / 1 |
| [Earth](omega12-stages.md) | 5 | 5,732 | 5 / 0 |
| [Fortress](omega12-fortress.md) | 1 | 1,088 | 1 / 0 |
| [Prison](omega12-prison.md) | 3 | 3,032 | 2 / 1 |
| **Total** | **30** | **32,320** | **27 / 3** |

The [manifest](../../../../config/functions.tsv) retains the prior prefix with
one [reviewed name migration](../../../../config/semantic-renames.tsv).
`pad_request_sample` at 800019C8 keeps its 40-byte digest. Of the new
functions, 29 have project descriptions and 800572C4 keeps its address
name despite an established kind-change contract. No original names
are claimed. Sixteen earlier matches (4,916 bytes) received their first
classification, 14 established and two partial. Two partial entries
(288 bytes) became established, and the current VI context description
was refined. The [ledger](../../../../config/semantics) counts these changes
separately from code coverage.

The 25 dispatch labels (100 bytes) and 15 effect switch words (60 bytes)
are relocated data. Neither contributes matching bytes. The 106
[register-constrained functions](../../../register-constraints.md) cover
111,920 bytes, overlapping some access-constrained functions. No
catalogued external SDK replacement, padding, experiment or PS1 code
earns new credit.

## What made the difference

### Read the posted request across scheduler transitions

[Delta III](../../delta/delta3.md) reached the right length with 95 raw edits.
One instruction of displacement can affect most of this routine. The
[compiler study](omega12-dispatch.md) measures individual changes both
before and after normalizing branch targets. Keeping the separate
locomotion paths, the lifetime of the actor argument and the masked
poll result recovers all 2,120 instructions and all 25 linked targets.
Four helper interfaces now express the history word, unsigned retry
index, count and run-test argument seen at their callers.

The [selector study](omega12-selector.md) separates installing a process
from posting a request. A successful pop clears the request. Replacement
can preserve it. An indexed entry saves the unsigned halfword and then
clears its storage. Either bypass can defer it. No clamp was added.
The direct analysis covers 37 request stores, 97 map calls and 34 history
calls. Its domain is 0–18 and 20–24. The internal slot 19 still needs
its correct label. This argument requires valid records, installed maps,
ordinary call and stack discipline and no unrelated corruption.

Eight unmodified-ROM boots in an instrumented emulator produced 1,740
request writes and 141 player entries. There were 128 indexed entries
and 13 gated bypasses. No out-of-domain write or overlapping observed
PI/SI transfer appeared. None of those bypasses carried a nonzero
request. These boots did not exercise the nine inherited sites or
second-side history loads. The separate seeded tests include all 25
requests on each inherited suffix and 75 deferred consumptions.
These limits are why the player process is still partial.

### Trace past the first allocation

Use the [catalog](../../../../config/target_access.tsv) to review each of the 20
units. There are 44 volatile and 13 delay-slot expressions. A macro can
cover several execution sites. The shared rule preserves the attempt,
address arithmetic, width and ordering even at base zero. A successful
write to a flat synthetic page says nothing about N64 translation.
The [exception probe](omega12-low-access.md) shows what the stock handler
does with six supplied CP0 outcomes. It cannot establish a hardware fault
or a hang. A protected run generally ends at the first inaccessible
operation. Writable runs cover subsequent operations. The nonvolatile
form is restricted to tested slots where the volatile spelling changed
GCC scheduling. Reverify on target, toolchain, caller or source changes
or return the site to assembly.

* **Negative control.** The draft included global 80044CB4 and 80047E10.
  Both compiled exactly. The initial test ended at a wait. After the
  wait the parent needs a partner published by the child. The
  [26-case replay](omega12-contacts.md) found missing publication on
  clone, actor and texture failures. The second phase can fail after a
  healthy first phase has cleared the link. We withdrew all 1,604 bytes.
  The trials remain reproducible. No supplied shortage establishes
  ordinary gameplay reachability.
* **Successor identity.** The [Earth monk](omega12-stages.md) acts on
  the actual next process. A failed pop can leave an older successor
  there. A separate forced reuse lets a later fade write to a new actor
  at the old address. The related [encounter effects](omega12-effects.md)
  show why a surviving address alone cannot prove owner identity.
* **Nested requests.** A tier popup can consume the last slot before
  the combo counter runs. The two existing implementations at 8002E104
  and 80032D28 retain the original attempts and ordering. The supplied
  pressure cases distinguish already updated XP from still pending
  display and reset work.
* **Cross-platform evidence.** Twenty paired emitter lifecycles check
  motion, skipping and final timing against the PS1 version. N64
  allocation tests are independent. The [synthesizer](omega12-voice.md)
  can keep recycling voices after update storage is exhausted. The
  [ramp](omega12-ramp.md) relies on the target divide-by-zero mask,
  with invalid-operation traps still enabled. Host behavior and audible
  output were not inferred from those tests.

## The remaining collision work

The [revised comparison](omega12-collision.md) is 9,496 / 9,520 bytes,
with the correct 0xE0 frame and 108 ordered direct calls. Aligned edits
fell from 801 to 201. There are still 2,077 different word positions.
Neither edit distance nor the length ratio measures coverage. The new
body accounts for six previously missing translation writes and the
third caller argument at 8002DD38. The maintained callee consumes two.
Reconcile that ABI before any admission.

We compared 260 opposing queries, 140 forward geometry queries, four
stops at the strike callee, five projectile placements and ten supplied
pressure traces. The [five command replays](omega12-contact.md) exercise
input history and rejection as well as contact. A successful high-punch
case on the test route assumes 20,000 XP. Fire clamps this to 3,350.
The tests do not establish a natural route to that state. No ordinary
pool exhaustion or timing claim follows. The two unguarded clone sites
still require individual review.

## Verification and provenance

The [tested checkpoint](https://github.com/smeagol44/MKMSZ-Decomp/commit/0fa2708ab91caf22cd1d45d2a8fff20313eb68e0)
is tree `72cc6b96f43640f244162e3023b7e8141ba2fb15`. Private builds
used the identical production inputs at [83454bc](https://github.com/smeagol44/MKMSZ-Decomp/commit/83454bca25e7e1372a0145425cfa2215b0563e5c).
The differences to the checkpoint are subsystem metadata, the isolated
partner replay and its report. The closing commits update documentation
and tracker metadata including [verification receipts](../../../../tracker/records/evidence.json).

* **Revisions and evidence.** See [build inputs](../../../targets.md), the
  [canonical Wiki](https://github.com/smeagol44/MKMSZ-Randomizer/tree/6c86468c31f58911ebf3b47762cfb7ac0b5579c1/wiki)
  and [analysis export](https://github.com/smeagol44/MKMSZ-Ghidra/blob/aaa499ccaf1d5d08260750571aeffdb4288508cf/analysis/functions.tsv).
  These informed candidate and caller selection. Final code, instruction
  addresses and control decisions were checked against USA Rev. 0.
  The PS1 comparison used the private unpacked ZIP, SHA-256
  `932790e05011acd0560ac490fa6a6930d17e6781d09e2965beb672a6bab576b2`.
  No new disc-reconstruction claim or donor code. The full-system
  [replay instructions](omega12-selector.md#reproduce) pin the emulator
  revision. No game image, extracted assets, dumps or emulator builds
  are distributed.
* **Source checks.** Against the intake audit, GCC 14.2.0 and pycparser
  3.00 found 112 signature groups needing review (down from 115), 56
  object groups out of 1,565 and 22 unresolved object names. The GNU
  label syntax is projected for parsing only. The linked comparison
  uses the real computed goto. Among 1,271 units the host diagnostic
  rejects 18 at 32 bits and 970 at 64 bits. Strict alignment warnings
  at 32 bits rose from 402 to 428. The pointer conversions and target
  memory accesses need explicit handling for any host port.
* **Regression scope.** All 20 target-access units recompiled and all
  13 site probes plus the handler check passed. All ten PS1 analysis
  and correspondence tests, 3,332 paired inventory cases, 65,536
  animation period cases and the synthetic Lua 5.4 controller-pool
  checks passed. These are separate from the media-free suite.
  A missing selector constant import was caught in replay validation.
  The repaired reader passed all eight fresh boots and new positive
  and negative controls. An early CI run caught six effects grouped as
  other. The subsystem map now assigns them to graphics and resources.
* **CI.** [291 media-free tests](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50756903492)
  passed without skips. The [tracker workflow](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50756903539)
  passed with desktop and mobile browser checks. Tracker metadata
  includes both held partner trials and the independently bounded
  collision and Ice Clone extents. The proposed preview remains separate
  from the published main snapshot.
* **Production.** The assembly, mixed and external SDK (ultralib
  `e24c836`) images all compared byte for byte with the clean 16 MiB
  ROM, SHA-256
  `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
  The mixed and external compiler reports agree, SHA-256
  `df180e122570b95643f57baa9bc9faaf430f192462dcc4b347141e0ed0579d0a`.
  All 2,203 intake rows (report SHA-256
  `cfe65a8b0757c6481936adbb214f2122da61fe159c410bd40aef2e2e7d6f0468`)
  and the 1,960 pinned rows survive. Comparing separately with
  `2918f1e` and the first full draft `9514c5c` showed exactly the two
  planned withdrawals. Every retained scoped extent, unit, compiler and
  digest survived both comparisons. The census, label placement, switch
  reconstruction and 39-vector scan passed. The local 291-test suite
  also passed after the subsystem correction.

Rebuild the intake and keep its mixed and audit reports outside the build
directories. The pinned comparison uses the original `c4710c7` report.
Run in a clean checkout with the [documented tools](../../../targets.md) and
research dependencies. The individual studies above include their
additional probes. The three workbench comparisons intentionally differ.
Run `make asm` again before the selector census. The external build
leaves listings without the replaced SDK ranges. The census correctly
rejects that incomplete input. Regenerating the stock listings restored
all 202,871 words without changing the comparison reports.

```sh
make n64-check ROM="$ROM" ULTRA="$ULTRA" PREVIOUS="$INTAKE"
python3 tools/verify_growth.py "$OMEGA6_REPORT" --omega6
python3 tools/switch_data.py "$ROM" | cmp - config/switches.tsv
python3 tools/switch_scan.py "$ROM"
python3 tools/gap_audit.py "$ROM"
python3 tools/coverage_map.py "$ROM"
make quality AUDIT_BASE="$INTAKE_AUDIT"
make target-access ROM="$ROM" PS1="$PS1_ZIP"
python3 tools/run_trace.py partner_reload "$ROM"
make asm ROM="$ROM"
python3 tools/selector_contract.py "$ROM"
python3 tools/run_trace.py fire_freeze "$ROM" --compare
python3 tools/run_trace.py contact_commands "$ROM" --compare
make behavior ROM="$ROM" PS1="$PS1_ZIP"
make ps1-test
make test
lua5.4 tests/bizhawk/controller_pool_test.lua
python3 tools/semantics.py
python3 tools/progress_dashboard.py --check
python3 tools/tracker_data.py --check
PYTHONPATH=tools python3 -m unittest discover -s tests -p 'test_tracker*.py' -v
python3 tools/tracker_data.py
```

## Recommendation for Omega XIII

Start with **spill placement and ownership across waits**. The
[gap audit](../../../../tools/gap_audit.py) now leaves 33,584 annotated hold
bytes and 17,288 bytes needing contract review. Only 64 bytes are in
its plain anchored group. These are disjoint research categories, not
estimates of recoverable coverage. A word-aligned 90% would need 25,684
more bytes. Three obvious compiler leads total only 12,280.

1. For 8002BADC compare both transform directions together. Reproduce
   the Y reloads from sp+70 and sp+78 at 8002BFAC and 8002D0D8 before
   spending time on downstream instruction swaps. A broad memory
   barrier or a forced t2 shifted other live values. Pair this effort
   with interruption and allocation traces, especially after a wait.
2. For [80061700](omega12-models.md), the model grid, trace the owner
   through 60 waits and force a release and reuse. The trial is the
   correct 2,116 bytes with 18 aligned edits left in the UV paths. The
   two recovered model controllers do not establish its cleanup contract.
3. [Ice Clone contact](omega12-contact.md) at 80059D6C has two word
   differences in 644 bytes. Pinning a3 displaced both earlier multiply
   results. Work from the live bounds at the bottom reload instead.
   Exercise the kind-12 response before and after owner release.

The remaining shifts at 80080ADC and 80082B7C still need a producer
bound or an exact defined expression. Explicit masking changed the IDO
output. The [Fire audio hold](../../tasks/task13.md) and the unconfirmed
[ordinary nested-pause timing](../11/omega11-bizhawk.md) are unchanged.
No original behavior was repaired. See the [handoff](../../../omega-handoff.md)
for practical restart checks and the review dependency.
