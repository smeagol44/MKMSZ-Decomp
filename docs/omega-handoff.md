# Omega handoff for the next campaign lead

If you're taking over Absolute Zero as the next Astra Pro instance, start
here. You can recover the working context without the previous chat or
private build directory. You lead investigation, integration and verification. Mark reviews independently.
The owner decides what to merge. Follow the [project direction](current-approach.md)
and the current assignment. Old targets and staffing notes belong to their campaigns.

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

### Last handoff · Omega XI

Read [XI](omega11.md) and check the disposition of [the integration
PR](https://github.com/smeagol44/MKMSZ-Decomp/pull/151). The verification
section identifies the tested production inputs. Intake was `3c0686b` through
#150. Compare both [histories](progress-history.tsv) and the [semantic
series](../tracker/records/semantic-history.tsv) to merged main before
budgeting the next wave. A squash can preserve all content without keeping
the same commit IDs. The player dispatch at `80028F3C` was reserved for
Opus during XI. Establish its current owner before touching it. Operation Delta's
[dispatch report](delta-dispatch.md) is research only: the unguarded jump is
a GCC computed goto through a `.data` label vector, so a match needs a `.data`
vector placement rule rather than a range proof. That removes a compiler-form
obstacle only. The selector's computed stores, aliasing and stale state across
controller replacement and restart remain open. [Operation Delta II](delta2.md) added that rule
(`config/label_vectors.tsv`); the trial now places through the production
path with 242 instruction edits and every vector slot structurally right.

Start by running `python3 tools/trace_fire_freeze.py "$ROM" --compare`.
Keep the [collision comparison](omega11-collision.md) linked with its own
symbols and separate the two call sites. On the regular Ice Blast route
the player temporarily marks its own actor. A tag alone cannot identify a
projectile. For a new route, log the move gate, stage cap, actual emitter
class and allocation ordinal before changing AI, cadence or placement.
The decisive result is a naturally reachable request with no child, or
a bound on simultaneous jobs that covers **each** allocation. A matching
call sequence across the whole routine is useful for aligning basic
blocks. It says little about the first load, branch sense or signed shift
inside each block. Preserve the five controls while extending coverage.

For pool work, count reachable slots separately from the scheduler's
count. Sixty-four initializer links produce 65 records. Across inventory
the two saved roots can overlap the live list. Ignore saved_next once
saved_head clears. [XI's rosters](omega11-lifetime.md) distinguish jobs
at their entry from sleepers with the same resume PC. Recover the latter's
immediate caller only for the checked wait frame and keep the bank. A raw
+6E0 word can be inherited or point to an actor that has since changed
hands. Check the allocation generation, even if the address looks perfect.

The [BizHawk procedure](omega11-bizhawk.md) provides an ordinary split
and rejoin control. Avoid another blind sweep of the same Start/Z intervals.
The missing observation is an input callback between the [two loads](omega11-lifetime.md#where-the-release-changes-the-result)
at `80013198` and `80014FE8`. Record the interrupted main PC,
SI publication, queue cursor, scheduler and pad, ideally on a replayable
input movie. Seeing both events at the end of a video frame is insufficient.
Start the next stage too. A later inventory can overwrite the roots that
explain a loss. An artificially queued release establishes consequences
only. It did show that a title round trip cannot be assumed to refill
the pool. A cold boot gives an independent control.

For stage processes ask what had to succeed for the parent to run and
which releases necessarily precede its **first** unguarded use. Trace the
launch prefix, reverse execution order, any intervening waits, loader exit
and the first task that can consume the returned slot. This admitted the
[Fire award motion](omega11-fire.md) while keeping the neighboring
three-target launch out. For [Water](omega11-water.md), the relevant
window ends at the first spiral actor. Its result cannot be extended
across a later wait. Track actor, controller, palette and texture lifetimes
separately. Each has different reset and failure behavior.

## Choose a tractable batch

Before dividing the work, write one line per candidate with its scope,
exclusive interval, supporting caller or independent boundary, nearest
existing experiment, first unresolved question and the observation that
would settle it. Use this to spot two patterns that change the order of work.

* Adjacent candidates can all depend on the same unproven allocator,
  selector or dispatch table. Count the dependency once in planning.
  Assign someone to that question before starting several compiler searches.
  Pair it with a small independent function whose callers and output are
  already understood. A failed proof should still leave a deliverable.
* Matching a caller can give several callees independent entry evidence. Look for an edge that makes a previously hypothetical caller
  concrete. Follow the call that *uses* the result, including a restart
  or table installation. Two mutually recursive drafts cannot establish
  each other's entry. The [actor-to-scene sequence](omega7-scene-tree.md)
  is a useful example of taking a group in dependency order.

For semantic work, start with a shared decision that appears in several
units. Good choices include who owns an image slot, what clears a wait,
or whether an item disappears after use. Define the smallest field view
that answers the question. If two access widths overlap, check the actual
big-endian byte lanes and the producer before making a common field.
An attractive full struct can force a false agreement across unrelated
views. Leave opaque bytes explicit. Keep the [canonical Wiki](https://github.com/smeagol44/MKMSZ-Randomizer/tree/main/wiki)
and [Ghidra export](https://github.com/smeagol44/MKMSZ-Ghidra/blob/main/analysis/functions.tsv)
nearby for search terms and cross-references. Check each against stock
code. A safeguard added by the randomizer can hide exactly the failure
the decompilation needs to preserve.

## How to test a hypothesis

* **Choose the next missing observation.** Refresh the [gap audit](omega6.md)
  for binary work. Filter `build/remaining.tsv` by scope and entry. For semantic
  work start with exact rows lacking a review or with a specific open limit.
  The old note on global `8001A60C` is a good sanity check. The incoming s3
  question survived in the notes after [stock layer records](omega8-scene.md)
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
  See the [pickup control](omega4.md) and [pose-dependent contact](omega5.md).
* **Use disagreement to design a small test.** For [equal-Y insertion](omega8-actor.md),
  Windows agreed with MKMSZ where Trilogy differed. At a [touching screen edge](omega8-scene.md#layer-sprites)
  both donors disagreed with MKMSZ. Try equality, zero and a one-unit change on each
  side before transferring any rule. A failed instruction comparison can
  still lead to a useful [call sequence](omega8-audio.md#voice-start).
  For archive selection see the [cross-engine findings](https://github.com/smeagol44/MKMSZ-Decomp/blob/2996bbed1f0e058ece416a483ab008802281b45c/docs/midway-contracts.md).
  The PlayStation archive provides Psy-Q and samples. For actual PS1 game
  code use the [existing analysis setup](../ps1/ghidra/README.md).
* **Diagnose the first wrong block before tuning.** A different call target,
  branch sense or load width deserves a contract check. For the same work
  with different registers, inspect live ranges at the first split or join.
  An unused-looking frame can come from residual spills. Padding would have
  obscured the real problem in [actor insertion](omega8-actor.md). Keep the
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
| IDO reloads a pointer across one direct call | Inspect callee visibility and private storage. At `80085C8C` and `80086B34`, exposing the real helper body changed allocation where more expression edits had stalled. Check the helper's independent digest as well as the group. See [interpreter and mute](omega8-audio.md) and [private statics](ido-bss.md). |
| GCC produces plausible code but switch destinations move | Compare case order, shared tails, vector ownership and placement, then the debug and assembler profiles of neighboring units. For `8000322C`, the unknown-tag path preserves incoming s1. Initializing it to a convenient default would invent behavior. See [Omega VII, batch 6](omega7.md). |
| Only two words trade places | Identify which path actually consumes each value. Try moving the definition to its narrowest valid lifetime. If a binding is justified, remove it in a disposable copy and record precisely what changes. Compare the initialized v0 in the [Earth restart](omega8-earth.md) with the incoming s1 above. The obligations differ. |
| A local match breaks its neighbors | Check for a changed prototype, signedness, header macro, literal pool, joint object or BSS assignment before splitting the unit. Compare all peers under their original flags. An isolated exact candidate is worth preserving even when the enclosing unit still fails. |
| GCC moves a guarded arm out of a loop and cross-jumps its tail | jump.c's `if (foo) bar; else break;` range swap. Any statement before the back edge that flow later deletes keeps the skip label alive and the arm inline. For `80028F3C` this took 114 edits to 53. Mark such a statement as inferred. See [Delta III](delta3.md). |
| A compare puts the value and the constant in each other's registers | Local-alloc first serves quantities with a hard-register suggestion. A value computed from a dying call result gets `$v0`, a loaded value doesn't. Check where the value comes from before reordering statements. See [Delta III](delta3.md#call-result-against-a-constant-12-edits). |

When GCC emits a standalone copy of a helper that the caller also
inlines, try an external inline definition and compare the copy and
all callers in one build. [The draw helpers](omega10-resident.md)
needed independent boundaries and changes to the same state, even
without a direct external call. For long debug-profile routines
count changed delay slots before reformatting. One line break can
affect several basic blocks. With the [swap profile](omega10-audio.md#delay-slot-swapping-and-switch-verification)
try one reviewed switch only. A placed vector still earns zero bytes.

A register name is a poor reason to add a parameter. Follow the value
back past the call delay slot, check a second caller and vary the incoming
bits when a probe is authorized. Distinguish a value the caller supplies
from one the callee actually consumes. Preserve unused stack words if
the original call emitted them. For a worked example see the texture upload calls
in [Omega VII, batch 10](omega7.md). Document any required constraint in the
[register inventory](register-constraints.md).

## What would justify revisiting a stalled lead?

These are leads, with no production credit. Addresses below are global N64
USA Rev. 0. Recheck the manifest first. Research PRs can contain tools absent
from main. Inspect them in separate worktrees and keep private inputs and
derived dumps out of Git. Reconstruct C independently from target evidence.
Never copy historical source into a trial or production implementation.

| Question | Evidence that could change the decision |
|---|---|
| Which collision sites can run under pressure? | Follow the [two contact routes](omega11-collision.md) above. At `800304C0` the auxiliary actor stores need an independent lifetime argument. The indirect call at `80030700` also needs [callback operand bounds](https://github.com/smeagol44/MKMSZ-Decomp/blob/2996bbed1f0e058ece416a483ab008802281b45c/docs/midway-contracts.md#animation-dispatcher-and-timing). |
| Are effect constructors interchangeable? | [Actor traces](omega11-actors.md) show why a guarded caller cannot establish a reserve for the unguarded users of `8005EF5C`. Bound overlapping effects across a full release cycle, including the temporary extra actor used in replacement. |
| Is another large Midway scan worthwhile? | The [scanner results](https://github.com/smeagol44/MKMSZ-Decomp/blob/1eedccdd1d2ef4de44d5379984386ff4dcc2bd3f/docs/midway-archive.md) leave four strong WESS placements blocked on [selector bounds](omega2-parameters.md), [two capacity failures](omega8-edit-space.md) or [marker activation](omega8-api.md). Look for a producer or caller that changes one of those conclusions before repeating the scan. |
| Can a burst finish with no child? | [The exact trial](omega11-process.md) distinguishes a missing successor from a pre-existing one. Follow a stock launch through the count update, including whether another job can occupy the successor and whether the child exits before decrementing. A count cap alone still permits a final request. |
| Can the inventory shift be written safely? | [The combination probe](omega10-resident.md) distinguishes the five-bit hardware shift count from the full ID used in the next comparison. Test a defined shift on the three held selectors before scaling a compiler search. Masking the entire ID changes the result. |

For a timing or lifetime investigation, log the process identity and
count how many times the slot has been allocated. A pool address can
name a different object after a yield. Capture the last known good state, the first changed word and who
wrote it. Sampling only at the end of the frame can hide allocation and
release in the same tick. Separate requested waits, scheduler visits and
video retraces. When a trace stops at a stub, list which later conclusions
depend on the stub's return. Follow the [runtime protocol](runtime.md)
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
  declarations. Starting with the shared base and restoring only the
  interior labels needed for code generation resolved the disagreements.
  [The camera views](../src/frame_camera.h) deliberately overlap.
  Register new units in [the subsystem map](../tools/coverage_map.py).
  A green treemap alone can still leave an unassigned group.
* For a large rename, compile body edits under the old names first.
  [Unit trials](unit-trials.md) compare complete rows literally with
  `--against`. A spelling change alone fails that comparison. Use
  [reviewed migrations](semantics.md) and the [full validator](../tools/verify_growth.py)
  across the rename. Keep historical hashes intact. Search old names in
  host harnesses, experiment inputs, IDO placement tables and tests as
  well as C callers. IX passed ROM comparisons while stale fixtures failed CI.
* A resident caller sometimes needs a bank-neutral label even when a
  stage implementation has a good name. See the [two retained imports](omega9-stages.md).
  Avoid repository-wide string replacement. Search the old spelling and
  classify each hit as active reference, tooling, frozen fixture or historical
  prose. A historic report referring to the old symbol can remain accurate.
* Capture separate snapshots around semantic changes when also adding
  matches. The [IX comparison](https://github.com/smeagol44/MKMSZ-Decomp/blob/eb4c6d6be8bef6dd92e0a92e2729103cc4bcd678/tools/semantic_diff.py)
  deliberately requires the same set of exact functions. Take the before
  snapshot after any matching batch, or do the semantic pass first.
  Count the union of renamed and edited definitions once. Rewriting
  references in hundreds of callers can turn a small contract change into
  a large diff. Point Mark to the few bodies where behavior is at stake.
* Keep review-only experiments outside production ancestry. On a stacked
  PR, inspect the actual base and diff after every parent merge. If a squash
  reintroduces earlier changes into the diff, recover the child-only range
  from the original parent and head before replaying it. Verify the new tree.
  The [tracker workflow](../.github/workflows/tracker.yml) targets main, so
  run the [local checklist](tracker.md) on intermediate branches too.
* When parallel branches both add checkpoints, retain the merged history
  and regenerate the new checkpoint from the reconciled inputs. Adding
  two rows of cumulative totals or choosing one generated SVG during a
  conflict loses the other branch's work. Compare the resulting tree to
  the one that was tested. Distinguish a new commit with identical contents
  from a change to compiler inputs. Tie each claim to the revision or
  specific inputs actually checked.

## Close every campaign here

Replace the last handoff with the campaign, tested revision, report link and
any difference from merged main. Retire resolved leads. Keep a failed approach
only if you can say what observation would justify retrying it. Leave the
next person one concrete first check, its decision criterion and any remaining
review dependency. For a stopped investigation, link the last reproducible
trial and state what was never verified. Keep totals and test receipts in
their existing ledgers. Include this update in the closing PR.
