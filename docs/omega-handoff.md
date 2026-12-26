# Omega handoff for the next campaign lead

Start from merged main and the [current assignment](current-approach.md).
The campaign lead investigates, integrates and verifies. Mark reviews
independently. The owner decides what to merge.

## Permanent maintenance rule

Update this handoff when a significant result, decision, blocker or unfinished
assignment changes the next campaign. A routine fix needs only its PR and
tests. Replace stale sections instead of appending a campaign diary. Keep
historical receipts in their existing reports. No separate report for work
whose evidence is adequately captured by the PR.

## Resume from a known tree

Use the [Atlas VI iteration guide](engineering/iteration.md) and
[Atlas VII verification policy](engineering/verification.md). Keep the configured
build directory, select a targeted check, then let CI cover the routine suites.
If a console report starts to need the native tree, restore full report inputs
in [CI](engineering/ci.md).

1. Fetch `origin/main`, record its SHA and inspect open PRs, their bases and
   reservations. Use a clean worktree at that SHA. Check [#68](https://github.com/smeagol44/MKMSZ-Decomp/issues/68)
   and the [scoped notes](../tools/gap_audit.py) before assigning work.
   A stale work-package exclusion or an idle branch alone cannot settle ownership.
2. Run the read-only checks below from the repository root. Substitute the
   bank and **start** of interest. The same address can be the previous
   function's exclusive end, or identify different code in another bank.
3. For matching work, reuse a retained verified compiler report for the
   merged intake and the last accepted batch. Rebuild intake only when the
   report is missing, untrustworthy or affected inputs changed. Keep reports
   outside build directories, keyed by SHA. For changes affecting N64 code,
   layout or build inputs, compare all three final ROMs and prior digests.
   Media-free CI cannot substitute for this private comparison.

```sh
python3 tools/progress_dashboard.py --check
python3 tools/semantics.py
awk -F '\t' '$7=="global" && $1=="8001A60C"' config/functions.tsv
git log --oneline -S'8001A60C' -- config/functions.tsv
```

### Aurora V · continuous campaign

[Build and play](../absolute-zero/RUN.md) with a private USA Rev. 0 image.
[Aurora V](campaigns/aurora/aurora5.md) clears five stages on the independent
[Sigma VI](campaigns/sigma/sigma6.md) input route. Expect `7dc16d36` after
37,376 steps at Prison. Keep live shared sound randomness separate from
the isolated tape policy. Preserve gameplay jobs started by 80002DA8,
slot lifetimes and the DMA owner of 802ECE30. The stock bucket order
includes sprites, floors, panels and HUD. Resume uses the original save
jobs and a local file. The 70 placed starts do not prove later clears.

Run the [campaign checks](../absolute-zero/README.md#campaign-private-regression)
and [Temple retries](../absolute-zero/README.md#temple-private-regression) when
replacing calls. Use strict lift verification on both. Look for register
inputs hidden from C such as Wind's rope index, check half-word aliases
and search projections before renaming. Keep Temple exit 4,381 and
`b1087c80`. Next record the shared-sound route and complete the last stages.

### Aurora VI · the definitive experience

[Aurora VI](campaigns/aurora/aurora6.md) fixed the looping sounds, which came
from starting sounds at the moment of the call instead of through the driver's
queue. It draws the queue as quads in space with the game's focal length
(`800BF304`), walks the scenery again for wide pictures and shows the story,
the ending and the credits, which every earlier build skipped. **Live play now
meets story pages.** A test that waits for a stage has to turn them, see
`leaf` in [campaign_paths.c](../absolute-zero/tests/campaign_paths.c). The
recordings still skip them, so their digests are the old ones. Run
`live_sounds` after any change to sound or processes, and `paired.py`, which
has story routes now, after any change to layouts.

### Prometheus III · native execution

[Prometheus III](campaigns/prometheus/prometheus3.md) left one mode, which is
faithful. It interprets 0 instructions on the campaign and 0 on Temple.
[What still needs the interpreter](campaigns/prometheus/prometheus3.md#what-still-needs-the-interpreter)
elsewhere has a list with reasons. **The interpreter stays** as the reference that
every comparison runs against.

A function that can wait inside a process needs a row in
[layouts.tsv](../byward/lift/README.md#exact-layouts). **Renaming is safe.** A row
depends on the function's address and on its lowered code without names. If a
build says that a layout describes another version of its source, the function
is interpreted until you run
[`derive.py --stale`](../absolute-zero/lift/README.md#where-the-rows-come-from) with
the image. After that run `derive.py --refine` on two seeds that nobody used,
then `paired.py`, which runs 116 routes on two complete machines. **Only the paired
runs decide.** **Never add a row by hand**, never replace an unset word with a
recorded value, and give each row of
[held.tsv](../byward/lift/README.md#held-functions) the kind that its evidence supports.

[Sigma IV](campaigns/sigma/sigma4.md) established three wait ticks per
step. Temple runs the stock waits and reactions together. Practice
still charges one. Keep solo `f33831c0`, duel `6d82f43a`, Night Signal
`a7755c63` and the [separate comparisons](../absolute-zero/README.md#optional-comparison-with-the-original-instructions).
The D3D12 failure remains open.

### Prometheus IV · memory and ownership

[Report and evidence](campaigns/prometheus/prometheus4.md) ·
[Private checks](../absolute-zero/README.md#memory-and-allocation-checks).
Keep code, overlays and the validated stack layouts in the core. New
shared data can use Byward regions. Store native-only fields in explicit
stage state. A loadout can prepare many independent bodies. A shared
dispatch PC cannot identify a fighter. The optional second pool blocks join
the ordinary free lists. Preserve original limits for simulation 1 clips.

### Gemini I · two fighters and Training

[Combat stabilization and moves](campaigns/gemini/stabilization.md) ·
[Original capability table](campaigns/gemini/gemini1.md) ·
[Private checks](../absolute-zero/README.md#training-and-fighter-ownership).
New Training uses simulation 4. Preserve its private player streams,
35 standing commands and paired landing test. Keep simulation 3 playback
on the old scripts, half-speed start and bounds. Run `native_combat.py`
with `--full` for changes to native attack ownership or recovery.
Keep the controller, actor and generation together. Inspect the victim's
stack and the bound child's owner separately. Match setup owns compiled
resources and the combined sound bank. Stage state owns the pair, move
notes and command histories. Changes of body and quick resets rebuild the
room. Retain the two-Jax negative controls, the native Sub-Zero finisher
against different players and the Fast Monk lethal combo comparison.
For a second human, start at `training_input` and `drive`. The scripted
source lacks full player command parity. The stock collision classes still
assume opposing sides. Keep the 17 extra native players in Training until
the missing traversal, resource and reaction contracts are verified.

### Atlas III · engine and application

[Atlas III](campaigns/atlas/atlas3.md) split the PC code. [byward/](../byward/README.md)
is the engine and names nothing of this game, [absolute-zero/](../absolute-zero/README.md)
is the application. **The dependency goes one way**, and `python3
tools/boundaries.py` fails on anything else. `native/` is gone, `AURORA_*`
options and variables are now `BYWARD_*`, and old ones are refused. A
[table](campaigns/atlas/atlas3.md#where-everything-went) translates older notes.
For a stop, start with the [Sentinel I procedure](campaigns/sentinel/sentinel1.md).
Use the private report, matching build and roster. The last input can be an
attempt. A digest difference is evidence to investigate. On partial weapon
banks, check the current controller and animation sentinel before assuming
a lifetime error. Keep unknown addresses fatal. Never attach the report to Git.

### Sentinel II · local replay

See the [campaign report](campaigns/sentinel/sentinel2.md) before changing
simulation entry, external actions, state checks or save encoding. Exercise
an older clip and cold playback with the installed roster. The visible
window is bounded, while preparation time grows with the hidden input prefix.
Keep compatibility at the logical tick boundary. Native
thread stacks, guest layouts and machine pointer identities stay private
to an execution. The existing cartridge save record has its own size contract.
Format 1 accepts simulation 3 for earlier Training and independent imported
rivals. Simulation 4 is specific to Training. Exercise edits in the hidden
prefix and the visible window, both dependencies and recordings from all
four simulation versions.

### Sigma VIII · names and readable source

[Sigma VIII](campaigns/sigma/sigma8.md) named 2,295 of 2,374 functions, the shared
globals and record fields, and gathered the files by topic. **Port old work
first:** run `python3 tools/rename_identifiers.py --port PATH` on tools or C from
a branch that predates it, read the list, then add `--apply`. Library routines
now have the library's names.

**One function lost its native form.** 8004CEA4 passes one of four arguments to a function that is now in the same file,
so it [falls back to the interpreter](campaigns/sigma/sigma8.md#one-function-fewer-runs-natively).
Do not force it without evidence for the other three.

**Give every new match a ledger row in the same PR.** A wrong name can be
replaced with `rename_function.py --correct`. Before calling a function dead or
looking for its caller, check [unreferenced.tsv](campaigns/sigma/sigma8/unreferenced.tsv).
It lists 402 functions that nothing in the image refers to.

[Sigma VII](campaigns/sigma/sigma7.md) has the front-end lab for menus, saves
and passwords. The save word `undeadScorpion` carries the Temple boss finish
into Prison.

### Omega XVIII · the library is settled

[Omega XVIII](campaigns/omega/18/omega18.md) links the whole Nintendo library from
external sources: 61,856 bytes of code and 6,416 of data, all equal. The 24,272
SDK bytes outside our C are complete. It is a GCC build slightly older than 2.0I.
Matching coverage is unchanged, and the two figures stay separate.

**First check.** Run `make sdk-library ROM="$ROM" ULTRA=../ultralib`. It needs
the pinned commit (`make sdk-source`). After promoting or resizing library C,
refresh the tables with `tools/sdk_library.py --record`, or the external build stops.

**One lead from it.** A guessed original name for an uninitialized global can be [tested against the linker's order](../tools/sdk_library.py)
(`bucket`). Only a misfit is conclusive. Open are the exact revision and 12 zero bytes in game code.

### Omega XVII · zero candidates in the mapped-byte audit

[Omega XVII](campaigns/omega/17/omega17.md) matched the last game and audio
functions and settled the library area. Exact C is 2,374 functions and 784,972
of 811,908 bytes (96.68%). The rest is not waiting for C: 24,272 bytes of
SDK code, 1,448 of maintained assembly and 1,216 of zeros.
Use and reachability are separate questions, and 84 reviews are partial.
[Omega XVI](campaigns/omega/16/omega16.md) had finished the overlays.

**First check.** Run `python3 tools/gap_audit.py "$ROM"`. It must list no
candidate. From here an Omega campaign improves source instead of coverage.
Start with the forms its report lists as inferred, then the 124 functions in the
[register inventory](register-constraints.md). Try the
[short-variable form](campaigns/omega/16/omega16.md#source-forms-that-settled-them)
on Water 802EEB34, whose `frame_gap` may be unnecessary.

**A match is lifted by default.** When exact C has an open runtime
question, add it to [lift_holds.tsv](../config/lift_holds.tsv). The native build
then keeps the original instructions. 80083694 and 80084C44 are held there by the
owner's decision, which accepts them for matching C only.

**A variable shift** whose count has no proven bound is written with
[TARGET_SHIFT_COUNT](campaigns/omega/17/omega17-audio.md#the-shift-count). The
owner accepted four sites. A new one needs its own review.

### Omega XV · the seven core blockers

[Omega XV](campaigns/omega/15/omega15.md) matched all seven game functions
that held the dependency core.

**First check.** Run `make target-access ROM="$ROM" PS1="$PS1_ZIP"`, then read
the [record rule](campaigns/omega/15/omega15.md#the-record-rule).
The owner approved it **for pinned N64 matching C only**. It is
neither native memory policy nor proof of occurrence in play. Spell every
later access with `TARGET_RECORD`, and add a probe that compares **all** low
bytes in the filled, writable and protected modes.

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

### Omega XIV · strike contact

[Omega XIV](campaigns/omega/14/omega14.md) added the
[Ice Clone contact](campaigns/omega/14/ice.md). [Sigma](campaigns/sigma/sigma.md)
covers the enemy decisions, [Sigma II](campaigns/sigma/sigma2.md) the characters
and their [stock tables](campaigns/sigma/sigma2-catalog.md).
Look up old labels by address or in the two rename tables.

Start at [source ownership](architecture.md). Resolve scope and start in
the manifest, then the unique unit stem under `src/n64`. Use
`source_tree.source`, including for older roots. Regrouped rows
have [one-way migrations](../config/unit-migrations.tsv). Use [the probe catalog](../tools/traces/README.md)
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
can belong to the opponent while facing follows the hero.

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
trace does not cover every writer. A nonzero inherited request
or a side-1 read before assignment would be a useful new observation.

The [BizHawk control](campaigns/omega/11/omega11-bizhawk.md) still needs a real input
callback between `80013198` and `80014FE8`. Record the interrupted PC,
SI publication, queue cursor and scheduler on a replayable movie.
End-of-frame samples cannot establish that ordering. Follow a loss
through the next stage before another inventory can overwrite the roots.
Treat saved_next as historical after saved_head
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

* **Choose the next missing observation.** Start with a partial ledger row
  that names a specific open limit.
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
  large batch. In XIII a scalar/array disagreement for 800A4C80 led to
  [a six-word region](campaigns/omega/13/omega13-collision.md#one-region-four-projection-paths).
  Inspect all aliases by numeric address before changing a declaration.
  Register new units in [the subsystem map](../tools/coverage_map.py).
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

## Handoff when work needs continuation

Update the relevant section with the tested revision, evidence link and
one concrete next step or blocker. Retire resolved leads. If there is no
meaningful continuation or architectural change, do not manufacture a
handoff. Keep totals and test receipts in their existing ledgers.
