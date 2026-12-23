# Omega handoff for the next campaign lead

Start from merged main and the [current assignment](current-approach.md).
The campaign lead investigates, integrates and verifies. Mark reviews
independently. The owner decides what to merge.

## Permanent maintenance rule

**Update this document at the end of every Omega campaign**, including
research-only work and early stops. Keep it compact and current. Aim for
**2,000–3,000 words** and exceed that only when genuinely necessary for
continuity. Update, consolidate or replace existing sections instead of
appending a new campaign diary. Remove obsolete information, resolved
blockers and redundant explanations. Link historical campaign reports for
evidence, detailed procedures and results. Keep an old example only while
it teaches a decision the next lead will still face.

## Resume from a known tree

1. Fetch `origin/main`, record its SHA and inspect open PRs, their bases and
   reservations. Use a clean worktree at that SHA. Check [#68](https://github.com/smeagol44/MKMSZ-Decomp/issues/68)
   and the [scoped notes](../tools/gap_audit.py) before assigning work.
   A stale work-package exclusion or an idle branch alone cannot settle ownership.
2. Run the read-only checks below from the repository root. Substitute the
   bank and **start** of interest. The same address can be the previous
   function's exclusive end, or identify different code in another bank.
3. For matching work, rebuild the [intake](targets.md) before editing.
   Keep its complete compiler report outside every build directory, keyed
   by SHA. Also keep the last accepted batch report. Comparing with both
   catches a lost intermediate match that the initial baseline cannot see.
   For source work, reserve time to compare the assembly, mixed and
   external SDK ROMs to the clean image. Media-free CI cannot do this.

```sh
python3 tools/progress_dashboard.py --check
python3 tools/semantics.py
awk -F '\t' '$7=="global" && $1=="8001A60C"' config/functions.tsv
git log --oneline -S'8001A60C' -- config/functions.tsv
```

### Sigma V · Temple, start to finish

[Sigma V](campaigns/sigma/sigma5.md) plays stock Temple from new game to Wind
in Unicorn. Aurora IV should replay the same
[pad tape](campaigns/sigma/sigma5/temple-tape.tsv) and match its
[events](campaigns/sigma/sigma5/temple-run.tsv) up to step 4,381. The
function list covers matched functions seen in the lab, not everything that runs.

**First checks.** `python3 tools/run_trace.py temple_run "$ROM" --check` (60 s),
then `python3 tools/overlay_host.py "$ROM" --stage temple`. Fix the three
[byte-order sites](campaigns/sigma/sigma5.md#running-temples-c-on-a-host)
before running that C on a PC. For another stage, start from
[temple_lab.py](../tools/traces/stages/temple_lab.py) and let the loading panel
run: it clears the player pointers on a retry. Before a rename, search `native/` too, because its
projection selects functions by name.

### Sigma IV · combat timing

[Sigma IV](campaigns/sigma/sigma4.md) explains the owner's Aurora III
feedback. Stock charges **three** ticks per step to every wait and Aurora
charges one. `native/tests/stock.py` shares that rule, so its agreement is
not evidence for timing. Aurora IV must land the charge together with the
stock reaction table, because the custom reaction only has the right length
by accident. Follow the [suggested order](campaigns/sigma/sigma4.md#suggested-order).

**First checks.** `python3 tools/run_trace.py fight_reference "$ROM" --check docs/campaigns/sigma/sigma4`
reproduces the reference tables, and `native_cadence "$ROM"` scores the
current native core against them. Each takes about a minute. When a probe
compares native and stock code, let the stock side keep its own clock.

Exact C is now 2,277 functions and 757,136 of 811,908 bytes (93.25%), with
the floor contact 80025ED4. Next largest gap: 8004BD28 (3,064 bytes).

### Omega XV · the seven core blockers

[Omega XV](campaigns/omega/15/omega15.md) matched all seven game functions
that held the dependency core, with fourteen more. No core blocker is left in assembly.

**First check.** Run `make target-access ROM="$ROM" PS1="$PS1_ZIP"`, then read
the [record rule](campaigns/omega/15/omega15.md#the-record-rule).
The owner approved it on 2026-12-22 **for pinned N64 matching C only**. It is
neither native memory policy nor proof of occurrence in play. Spell every
later access with `TARGET_RECORD`, and add a probe that compares **all** low
bytes in the filled, writable and protected modes. Try Prison 802F0754
(1,484 bytes) next.

**Before binding a register,** try the [five source forms](campaigns/omega/15/omega15-shared.md#source-forms-that-settled-them).
Reusing the selector pointer for its own offset removed six bindings. A
binding can also *block* a match: it marks the register as used and disables
[global eviction](campaigns/omega/15/omega15-collision.md#two-compiler-mechanisms).
Keep captures of incoming state even when the bytes match without them.

### Sigma III · Fire, the reference overlay

For the next overlay follow the [seven steps](campaigns/sigma/sigma3.md#applying-this-to-the-other-overlays),
starting with Bridge, whose text already matches. Fire's 27 host scenarios
must still agree. Floors flagged 0x77 pass a step at +B4 to the
[floor contact](../src/n64/resident/combat/floor_contact.c).

### Aurora III · native checkpoint

[Temple encounter](campaigns/aurora/aurora3.md) dispatches two fighters
with recovered approach, contact helpers, damage and palette lifetimes.
Keep owner-tested solo f33831c0, duel 6d82f43a and Night Signal a7755c63.
Run [both instruction comparisons](../native/README.md#optional-comparison-with-the-original-instructions),
then verify on [devices](../native/RUN.md).

### Omega XIV · strike contact

[Omega XIV](campaigns/omega/14/omega14.md) added the 644-byte
[Ice Clone contact](campaigns/omega/14/ice.md) match in
[#164](https://github.com/smeagol44/MKMSZ-Decomp/pull/164).
[Sigma](campaigns/sigma/sigma.md)
classified the resident enemy decisions and shared random generator.
[Sigma II](campaigns/sigma/sigma2.md) classified the character systems in
8002B000–80061000 and lists the [stock character tables](campaigns/sigma/sigma2-catalog.md).
Look up old `func_` labels by address.

Start at [source ownership](architecture.md). Resolve scope and start in
the manifest, then the unique unit stem under `src/n64`. Use
`source_tree.source`, including for older roots. The 78 regrouped rows
have [one-way migrations](../config/unit-migrations.tsv). Keep a fresh
post-merge baseline for future additions. Use [the probe catalog](../tools/traces/README.md)
and [report index](README.md) to translate old commands. Review #155
accepted XII's access sites individually. Continue reviewing every new site.

**PS1 as a second view.** Look a routine up in `ps1/prism3/correspondences.tsv`.
[Prism III](campaigns/prism/prism3.md) pairs every unmatched game routine and
lists candidate platform seams. Waits scale with retraces, movement does
not. [Cadence](campaigns/prism/prism2-runtime.md) still lacks PS1 and console
observations. Ask before any emulator run.

**Query effects.** The [three AI entries](campaigns/omega/14/queries.md)
exercise the real wrapper and core. A kind-12 branch can emit and
request sound even on a 4000 result. For every change rerun
`contact_bounds`, `strike_queries` and `fire_freeze` with `--compare`.
Hold placement and facing independently. The position snapshot
can belong to the opponent while facing keeps following the hero.

**Choose independent controls.** For an interrupted effect log the saved
controller generation, current actor slot, active/free membership, texture
busy bit, palette active word and cache count. A cleared cache can coexist
with live backing slots at [Temple handoff](campaigns/omega/13/omega13-stages.md). The
[conditional nested quit](campaigns/omega/13/omega13-companions.md#isolating-a-live-resource-owner)
gives the opposite ordering. Trace through the next owner before inferring
a leak. Use the [model grid](campaigns/omega/13/omega13-model.md) as a positive control for
late owner reloads and [Ice Clone](campaigns/omega/13/omega13-ice.md) for snapshot coordinates
with a surviving actor link. Never cache either pointer at launch without
checking the reload site.

**Split allocation questions at the first use.** An attempted store
to a fixed offset from a zero result can be measured even when the
hardware outcome is unknown. A later access through an ordinary pointer,
a required successor or a saved owner across a wait needs independent
evidence. Follow the consumer beyond its next wait. [Two exact actions](campaigns/omega/12/omega12-contacts.md)
failed that review even with a free controller.
In Earth the old successor can survive a failed allocation. In a
[staggered release](campaigns/omega/12/omega12-effects.md) a valid pool address can already
belong to someone else. Track the live list, free list and allocation
generation separately from the scheduler count.

For a proposed access site run
`make target-access ROM="$ROM" PS1="$PS1_ZIP"`. Audit the effective
address, operand width, issuing PC and order for success, writable
failure and protected failure. GCC 2.7.2 keeps volatile writes out of
delay slots. Restrict the alternate form to individually checked delay
stores. Verify each [catalog](../config/target_access.tsv) row against
its test. Counts alone cannot catch a changed offset or the wrong probe.
Do not infer a mapping, hang or ordinary capacity guarantee from either
synthetic page mode. A different compiler or target requires renewed
evidence or a return to assembly.

After `make n64-check`, regenerate listings with `make asm ROM="$ROM"`
before running the selector tools. The external SDK build leaves gaps
in the listings, so the all-word check will fail even on the right ROM.
For [player dispatch](campaigns/omega/12/omega12-dispatch.md) use the actual linked label
vector and compare normalized and raw edits. The GNU label projection
in the source audit is for parsing only. Check [pending requests](campaigns/omega/12/omega12-selector.md)
through release, pop and installation. Replacing an entry can leave
the halfword intact. A gated pass preserves it. A later indexed entry can consume it. The live
trace is particularly useful for checking aliases and DMA destinations.
Its eight boots do not cover every writer. A nonzero inherited request
or a side-1 read before assignment would be a useful new observation.

The [BizHawk control](campaigns/omega/11/omega11-bizhawk.md) still needs a real input
callback between `80013198` and `80014FE8`. Record the interrupted PC,
SI publication, queue cursor and scheduler on a replayable movie.
End-of-frame samples cannot establish that ordering. Follow a loss
through the next stage before another inventory can overwrite the roots.
Sixty-four initializer links produce 65 records. In isolation saved
roots can overlap the live list. Treat saved_next as historical after saved_head
clears. See [XI's rosters](campaigns/omega/11/omega11-lifetime.md) for sleeper attribution.

## Choose a tractable batch

For each candidate record scope, exclusive interval, boundary evidence,
nearest experiment, first unresolved question and the observation that
would settle it. Resolve shared blockers once. Pair hard investigations
with an independent, well-understood target. A caller can establish a
callee through its use of the result or a restart, but two recursive
drafts cannot establish each other. See [actor to scene](campaigns/omega/07/omega7-scene-tree.md).

For shared fields check the producer, width and big-endian lanes. Leave
opaque bytes explicit. Use the [Wiki](https://github.com/smeagol44/MKMSZ-Randomizer/tree/main/wiki)
and [Ghidra export](https://github.com/smeagol44/MKMSZ-Ghidra/blob/main/analysis/functions.tsv)
as leads. Verify against stock code because randomizer safeguards can
hide the original failure.

## How to test a hypothesis

* **Choose the next missing observation.** Refresh the [gap audit](campaigns/omega/06/omega6.md)
  with `python3 tools/gap_audit.py "$ROM" --goal 90`. Filter `build/remaining.tsv` by scope and entry. For semantic
  work start with exact rows lacking a review or with a specific open limit.
  The old note on global `8001A60C` is a good sanity check. The incoming s3
  question survived in the notes after [stock layer records](campaigns/omega/08/omega8-scene.md)
  explained it and the function matched. An old trial can also be useful
  after its PR goes quiet. [#122](https://github.com/smeagol44/MKMSZ-Decomp/pull/122)
  supplied the starting point for the later clipped-face match.
* **Follow a value through a decision.** Start at the writer, find the
  consumer that branches on the value, then vary the input across that
  boundary. Include assembly callers. Two apparently void pad wrappers
  survived C-only audits because the caller consuming v0 was still assembly
  ([IX input evidence](https://github.com/smeagol44/MKMSZ-Decomp/blob/eb4c6d6be8bef6dd92e0a92e2729103cc4bcd678/docs/omega9-actors.md)).
  For a replay, deliberately break the hypothesized dependency once.
  If the trace still agrees, the harness may be supplying the answer.
  See the [pickup control](campaigns/omega/04/omega4.md) and [pose-dependent contact](campaigns/omega/05/omega5.md).
* **Use disagreement to design a small test.** For [equal-Y insertion](campaigns/omega/08/omega8-actor.md),
  Windows agreed with MKMSZ where Trilogy differed. At a [touching screen edge](campaigns/omega/08/omega8-scene.md#layer-sprites)
  both donors disagreed with MKMSZ. Try equality, zero and a one-unit change on each
  side before transferring any rule. A failed instruction comparison can
  still lead to a useful [call sequence](campaigns/omega/08/omega8-audio.md#voice-start).
  For archive selection see the [cross-engine findings](research/midway-contracts.md)
  and the [Trilogy scanner](research/midway-archive.md).
  The PlayStation archive provides Psy-Q and samples. For actual PS1 game
  code use the [existing analysis setup](../ps1/ghidra/README.md).
* **Diagnose the first wrong block before tuning.** A different call target,
  branch sense or load width deserves a contract check. For the same work
  with different registers, inspect live ranges at the first split or join.
  An unused-looking frame can come from residual spills. Padding would have
  obscured the real problem in [actor insertion](campaigns/omega/08/omega8-actor.md). Keep the
  smallest losing variant and the first change it causes. Stop permuting
  once every remaining candidate depends on the same unproved assumption.

## When the compiler is the remaining obstacle

Reproduce the last losing trial unchanged once. Record the source revision,
compiler and assembler profile, translation unit, linked start, emitted
length, first divergent instruction **and what it does**. If those differ
from the old report, first find the change in context. An isolated edit
count and a linked word difference measure different things.

| Symptom | What to try before another sweep |
|---|---|
| IDO reloads a pointer across one direct call | Inspect callee visibility and private storage. At `80085C8C` and `80086B34`, exposing the real helper body changed allocation where more expression edits had stalled. Check the helper's independent digest as well as the group. See [interpreter and mute](campaigns/omega/08/omega8-audio.md) and [private statics](engineering/ido-bss.md). |
| GCC produces plausible code but switch destinations move | Compare case order, shared tails, vector ownership and placement, then the debug and assembler profiles of neighboring units. For `8000322C`, the unknown-tag path preserves incoming s1. Initializing it to a convenient default would invent behavior. See [Omega VII, batch 6](campaigns/omega/07/omega7.md). |
| Only two words trade places | Identify which path actually consumes each value. Try moving the definition to its narrowest valid lifetime. If a binding is justified, remove it in a disposable copy and record precisely what changes. Compare the initialized v0 in the [Earth restart](campaigns/omega/08/omega8-earth.md) with the incoming s1 above. The obligations differ. |
| A local match breaks its neighbors | Check for a changed prototype, signedness, header macro, literal pool, joint object or BSS assignment before splitting the unit. Compare all peers under their original flags. An isolated exact candidate is worth preserving even when the enclosing unit still fails. |
| GCC moves a guarded arm out of a loop and cross-jumps its tail | jump.c's `if (foo) bar; else break;` range swap. Any statement before the back edge that flow later deletes keeps the skip label alive and the arm inline. Compare the [Delta III](campaigns/delta/delta3.md) experiment with the [production paths](campaigns/omega/12/omega12-dispatch.md) before keeping a dead assignment. |
| A compare puts the value and the constant in each other's registers | Local-alloc first serves quantities with a hard-register suggestion. A value computed from a dying call result gets `$v0`, a loaded value doesn't. Check where the value comes from before reordering statements. See [Delta III](campaigns/delta/delta3.md#call-result-against-a-constant-12-edits). |

When GCC emits a standalone copy of a helper that the caller also
inlines, try an external inline definition and compare the copy and
all callers in one build. [The draw helpers](campaigns/omega/10/omega10-resident.md)
needed independent boundaries and changes to the same state, even
without a direct external call. For long debug-profile routines
count changed delay slots before reformatting. One line break can
affect several basic blocks. With the [swap profile](campaigns/omega/10/omega10-audio.md#delay-slot-swapping-and-switch-verification)
try one reviewed switch only. A placed vector still earns zero bytes.

A register name is a poor reason to add a parameter. Follow the value
back past the call delay slot, check a second caller and vary the incoming
bits when a probe is authorized. Distinguish a value the caller supplies
from one the callee actually consumes. Preserve unused stack words if
the original call emitted them. For a worked example see the texture upload calls
in [Omega VII, batch 10](campaigns/omega/07/omega7.md). Document any required constraint in the
[register inventory](register-constraints.md).

## What would justify revisiting a stalled lead?

These are leads, with no production credit. Addresses below are global N64
USA Rev. 0. Recheck the manifest first. Research PRs can contain tools absent
from main. Inspect them in separate worktrees and keep private inputs and
derived dumps out of Git. Reconstruct C independently from target evidence.
Never copy historical source into a trial or production implementation.

| Question | Evidence that could change the decision |
|---|---|
| Can commands 11 and 16 or [Earth slot 6](campaigns/omega/14/omega14-actors.md) meet an empty pool in play? | The code matches either way. Restore the trigger, monks and emitters omitted by the delayed gate fixture. Track every generation across its 298 ticks and check which links survive. The forced recycle and 21-actor detached suffix establish consequences only. |
| Is another Midway scan worthwhile? | Find a new producer for [WESS selectors](campaigns/omega/02/omega2-parameters.md), [capacity failures](campaigns/omega/08/omega8-edit-space.md) or [marker activation](campaigns/omega/08/omega8-api.md) first. A five-bit shift mask still changes code generation. Preserve the full ID for subsequent comparisons. |

For a timing or lifetime investigation, log the process identity and
count how many times the slot has been allocated. A pool address can
name a different object after a yield. Capture the last known good state, the first changed word and who
wrote it. Sampling only at the end of the frame can hide allocation and
release in the same tick. Separate requested waits, scheduler visits and
video retraces. When a trace stops at a stub, list which later conclusions
depend on the stub's return. Follow the [runtime protocol](research/runtime.md)
for any authorized full-system observations.

## Integration traps from the last waves

* Split parallel work by owned translation units. Give one integrator the
  shared headers, manifest, digests and generated views. Compile every
  consumer after a header change. Use separate worktrees for concurrent
  builds, census runs and tests. For an authorized comparison in Bash,
  assign the private ZIP path to `PS1_ZIP` and pass it explicitly
  (`make behavior PS1="$PS1_ZIP" ROM="$ROM"`). A noninteractive child
  shell can clear its special `PS1` variable.
* Run `make quality AUDIT_BASE=...` against intake before freezing a
  large batch. In X the exact frame loop disagreed with eight storage
  declarations. In XIII a scalar/array disagreement for 800A4C80 led to
  [a six-word region](campaigns/omega/13/omega13-collision.md#one-region-four-projection-paths).
  Inspect all aliases by numeric address before changing a declaration.
  Register new units in [the subsystem map](../tools/coverage_map.py).
  A green treemap alone can still leave an unassigned group.
* For a large rename, compile body edits under the old names first.
  [Unit trials](engineering/unit-trials.md) compare complete rows literally with
  `--against`. A spelling change alone fails that comparison. Use
  [reviewed migrations](semantics.md) and the [full validator](../tools/verify_growth.py)
  across the rename. Keep historical hashes intact. Search old names in
  host harnesses, experiment inputs, IDO placement tables and tests as
  well as C callers. IX passed ROM comparisons while stale fixtures failed CI.
* A resident caller sometimes needs a bank-neutral label even when a
  stage implementation has a good name. See the [two retained imports](campaigns/omega/09/omega9-stages.md).
  Avoid repository-wide string replacement. Search the old spelling and
  classify each hit as active reference, tooling, frozen fixture or historical
  prose. A historic report referring to the old symbol can remain accurate.
* Capture separate snapshots around semantic changes. The
  [definition comparison](../tools/semantic_diff.py) requires identical
  scoped sets. Take the before snapshot after any matching batch or run
  the semantic pass first. Count renamed and edited definitions once.
* Keep experiments outside production ancestry. After a parent merge
  check the actual base and replay only the child range when needed.
  Preserve merged history and regenerate reconciled checkpoints and
  graphics. Run the [tracker checklist](tracker.md) on intermediate
  branches. Identify each tested tree or input set precisely.

## Close every campaign here

Replace the last handoff with the campaign, tested revision, report link and
any difference from merged main. Retire resolved leads. Keep a failed approach
only if you can say what observation would justify retrying it. Leave the
next person one concrete first check, its decision criterion and any remaining
review dependency. For a stopped investigation, link the last reproducible
trial and state what was never verified. Keep totals and test receipts in
their existing ledgers. Include this update in the closing PR.
