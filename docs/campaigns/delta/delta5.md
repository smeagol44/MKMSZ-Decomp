# Operation Delta V · Research reconciliation

> Status: the four WESS holds below are exact C since [Omega XVII](../omega/17/omega17-audio.md).
> The open questions about their callers and producers stand.

Research and documentation only. No production input changes and no metric
changes. Intake is merged `main` at `d831bec` (#158). Addresses are global
N64 USA Rev. 0 unless a bank is named. Sizes are exclusive byte extents.

Four research PRs from Omega VII and VIII were still open after the
project had moved on by six campaigns. This report decides what each one
still contributes, moves that into `main` and lists what remains open.
The four PRs and their branches are left untouched. Whether any of them
closes is the owner's decision, separate from merging this one.

## Disposition

| | [#118](https://github.com/smeagol44/MKMSZ-Decomp/pull/118) | [#122](https://github.com/smeagol44/MKMSZ-Decomp/pull/122) | [#135](https://github.com/smeagol44/MKMSZ-Decomp/pull/135) | [#136](https://github.com/smeagol44/MKMSZ-Decomp/pull/136) |
|---|---|---|---|---|
| Head, base | `f2269631` on #117's `omega-vii/sequence-commands` (draft) | `fea77b3d` on #121's `omega-vii/texture-tables` | `1eedccdd` on #134's `omega-viii/split-vector` | `2996bbed` on #135's branch |
| Objective | Keep three isolated matches and ten nonmatching GCC and IDO trials outside coverage | Keep two isolated matches, the clipped scene trial and open allocation decisions outside coverage | Trilogy archive scanner, synthetic tests and a cross-engine contract study | Bound the direct player requests and report the Omega VIII result |
| Independent review | Mark reproduced the Water evidence (19 Dec). Research only | None recorded | None. Mark noted on #134 that it adds no coverage | None. Same note |
| Findings now | 12 of 13 candidates are maintained C. 80084C44 is still held | 2 of 3 candidates are maintained C. 80084C44 is still held. Three of four allocation sites still open | The four WESS holds are unchanged. Six anchored entries, 800258FC and 80003700 now match | The player process matches as a computed goto. The static census is replaced by the selector analysis |
| Superseded | All C drafts except the Water counterexample probe | 80003700 and 8001ACF4 drafts. The 8006D004, 800167D8, 80044598, 80045EFC, 8003C5CC and 80053028 questions | Its gap-audit edits (reapplied selectively). Its 80003700 and 800258FC hold text | `trace_action_requests.py`, its test, the 97/37 site census, its 80028F3C note and the next-campaign list |
| Preserved here | [Water signed-wait probe](../../../experiments/delta5/README.md#water-signed-wait) | [80084C44 trial and check](../../../experiments/delta5/README.md#wess-marker-callback-at-80084c44). Allocation sites as gap-audit notes | [Scanner](../../../tools/midway_archive.py), [tests](../../../tests/research/test_midway_archive.py), [archive report](../../research/midway-archive.md), [engine study](../../research/midway-contracts.md), [Omega VIII archive section](../omega/08/omega8.md#archive-evidence) | [Dispatcher comparison](../../research/midway-contracts.md#player-request-dispatcher) and [Omega VIII result references](../omega/08/omega8.md#result-references) |
| Still open | 80084C44 producer and ABI | 80084C44. Allocation success at 80056420, 80062010, 8005E1FC and Temple 802EF6DC | 80080ADC, 80082B7C, 80083694, 80084C44. 800304C0 | Computed stores, aliases and stale state for +6DC |
| Recommendation | **Keep open for reference** unless the owner changes that decision | Close | Close, together with or after #136 | Close, before or with #135 |

Merging this PR closes nothing. The owner asked earlier that #118 stay
open, and this report establishes only that its evidence is preserved.
For #122, #135 and #136, closing is a separate recommendation for the
owner to decide after this merges. If #135 and #136 are closed, close
#136 first or both at once: #136's base is #135's head branch, so
deleting that branch first would close #136 without its history being
considered. Keep all six branches until both are closed.
Commit permalinks used in historical reports keep working through
GitHub's pull request refs after closure.

## Omega VII candidates (#118, #122)

Every row reached `main` through independent C written by a later
campaign. No old draft was promoted. Edits are the PR's own figures.

| Scope and entry | Bytes | Old result | Resolution | Evidence now |
|---|---:|---|---|---|
| Global 8000C6D8 | 640 | Exact, signed-division hold | #151 | [Decisions](../omega/11/omega11-decisions.md) |
| Fortress 802EFD2C | 108 | Exact, stream-producer hold | #150 | [Stage peers](../omega/10/omega10-stages.md) |
| Water 802ECE30 | 712 | Exact, capacity hold | #150 | [Water](../omega/10/omega10-water.md#selector-six-setup--802ece30802ed0f8) |
| Earth 802EDF50 | 3,420 | 92 edits | #150 | [Stages](../omega/10/omega10-stages.md) |
| Global 8001A3B0 | 604 | 79 edits | #133 | [Vertex projection](../omega/08/omega8-scene.md#vertex-projection) |
| Global 8001B1CC | 880 | 69 edits | #119 | [Omega VII scene](../omega/07/omega7-scene.md) |
| Global 80019228 | 2,556 | 600 edits | #150 | [Scene](../omega/10/omega10-scene.md) |
| Global 8001ACF4 | 1,240 | 29 edits (#122) | #127 | [Clipped faces](../omega/08/omega8-scene.md) |
| Global 80003700 | 684 | Exact, lifetime hold (#122) | #150 | [Tagged wait](../omega/10/omega10-resident.md#tagged-fighter-wait-at-80003700) |
| Global 80084D68 | 224 | 27 edits | #120 | [Omega VII audio](../omega/07/omega7-audio.md) |
| Global 80084E48 | 236 | 4 edits | #120 | Same |
| Global 800850CC | 64 | 1 edit | #120 | Same |
| Global 80087E94 | 264 | 10 edits | #120 | Same |
| Global 80086B34 | 420 | 53 edits | #129 | [Omega VIII audio](../omega/08/omega8-audio.md) |
| **Global 80084C44** | **292** | 1 edit (#118), exact (#122) | **Held** | [Marker API](../omega/08/omega8-api.md) |

The Water match left one piece of #118 cited but unmerged. Omega X bounds
the first clone when at most 32,768 retraces accumulate between a dispatch
reset and each wait-one test. #118's synthetic 0x8001 case is the example
outside that domain. Its probe moves to `experiments/delta5` unchanged.
`docs/campaigns/omega/10/omega10-water.md` now links there instead of the PR branch.

The 80084C44 trial is preserved because nothing else on `main` reproduces
the isolated match. It needed two field-name migrations to compile against
the current `SequenceState`. It must not be promoted on this evidence: the
recorded hold is an active-record producer and a callable target, not code
generation. The Omega VII `aim.c` and `fortress_trigger.c` trials already
on `main` are historical inputs for their reports and stay as they are.

#122's "other decisions" list, rechecked against `main`:

| Item | Now |
|---|---|
| 80056420 (store at 800564C4) | Assembly. Stores through the [selector](../omega/12/omega12-selector.md) result at +9C with no null test. Note added |
| 80062010 (store at 800620E0) | Assembly. Stores through controller +6E0 after the selector call with no test. Note added |
| 8005E1FC (store at 8005E2A0) | Assembly. Shown to fault at 9C under a synthetic shortage in [Omega XIII](../omega/13/omega13-lifetime.md). Note added |
| Temple 802EF6DC (store at 802EF768) | Assembly. Already noted, [Omega XIII stages](../omega/13/omega13-stages.md) |
| 8006D004, 800167D8, 80044598, 80045EFC (call at 800460EC), 8003C5CC, 80053028 | All maintained C (#155, #150, #150, #150, #151, #150) |

Delta V read the two new store sites from the stock ROM. The census sizes
in `config/frontier_task5.tsv` are 404, 644 and 820 bytes. These are
review estimates and earn nothing.

## Midway archive research (#135)

**Kept.** The scanner reads the compressed archive in memory after
checking its SHA-256. It never executes a member or writes one to disk.
It masks only the declared relocation fields, checks graph and data
conflicts, keeps overlay scope in every key and searches 13 ordered runs.
Its manifest-dependent check compares the four context routines with
the `controller` unit, which is identical on `main` and at `00d9549`.
No change to the tool was needed. Its seven synthetic tests use invented
words and symbols.

The two reports keep their measured counts with their dates. Each now
starts with a status note and marks the entries that later campaigns
settled:

* The six anchored animation and input entries matched in #126. The
  archive evidence corroborates boundaries and was not the promotion
  evidence.
* 800258FC and 80003700 matched in #150 with their own lifetime
  arguments. Their #135 hold text is kept as history under a status note.
* 800304C0 is still assembly. The current question is in
  [Omega XIII](../omega/13/omega13-animation.md). `main`'s note is kept instead of
  #135's older one.
* The four WESS placements are still the only strong archive leads
  outside the manifest: 80080ADC and 80082B7C (shift count), 80083694
  (slot capacity) and 80084C44 (callback). They total 2,764 bytes.

**Proprietary content review.** The kept files hold SHA-256 identifiers,
member paths, archive addresses, line-number citations, a few historical
identifiers marked as comparison labels and paraphrased behavior. They
contain no source text, binary bytes, extracted assets or generated
result tables. `--details` output remains private by instruction.

**Not rerun.** The archive and the PS1 image were not available to Delta V.
The reported 49 linked objects, 2,895 debug extents, 191 placements and
13 runs are the author's measurements. Confidence is as stated in each
report: a `unique` pair is strong static evidence for a shared body, and
none of it is matching evidence for MKMSZ.

## Player dispatcher research (#136)

| Contribution | Status |
|---|---|
| Static census of 97 map installations and 37 request stores | **Superseded** by [selector_contract.py](../../../tools/selector_contract.py), which adds annulled delay slots and finds the same 0–18 and 20–24 domain |
| Value 19 has no direct producer | **Corroborated** and explained. 800299E4 is an internal re-entry label ([Delta I](delta-dispatch.md)) |
| 132 event and map pairs exercised through the 34 wrappers | **Partly covered.** `main` checks the 34 history calls and the six map bases statically. The pair execution itself was not ported, because the tool also depends on private inputs and on module names that have changed |
| Trilogy MKJOY.O guard at 22 entries | **Unique, kept.** Importing it would suppress requests 22–24 |
| PS1 dispatcher at 8003A674 | **Unique, kept** as historical evidence. Not rerun, and outside the current PS1 work |
| Role call counts against Trilogy | **Unique, kept** |
| Computed stores, aliases and stale state | **Still open.** Delta I and #136 recommend the same live watch |
| `dispatch-alias:omega8-dispatch` note for 80028F3C | **Obsolete.** The routine matched in #155 |
| Omega VIII result and digests | **Kept** in [Omega VIII](../omega/08/omega8.md#result-references). Totals agree with `progress-history.tsv` |

`docs/omega8-dispatch.md` is not added. Its unique parts are in the
engine study, and its "remaining proof" restates the open item above.

## Notes and reservations

The [gap audit](../../../tools/gap_audit.py) is now the single list of these
leads. Delta V adds five notes and leaves the other 23 unchanged.

| Scope and entry | Note | Source |
|---|---|---|
| Global 80083694 | `capacity:omega8-edit-space` | #135, still valid |
| Global 80084C44 | `callback:omega8-api` | #118, #122, #135 |
| Global 80056420 | `allocation:delta5` | #122, rechecked |
| Global 80062010 | `allocation:delta5` | #122, rechecked |
| Global 8005E1FC | `allocation:omega13-lifetime` | #122 and Omega XIII |

Not carried over: #135's `lifetime:PR122` (80003700) and
`lookup:midway-contracts` (800258FC), both matched. #135's
`callback+allocation` note for 800304C0, replaced on `main`. #136's
80028F3C note, matched. #135's removals of 800888F0, 8007DEE8 and
8001A60C were already done on `main`.

The new notes feed the tracker's holds panel through `tools/tracker_data.py`.
No trial size is recorded for them in `tracker/records/trials.json`,
because the tracker takes those sizes from a ROM-backed gap audit run.

[Issue #68](https://github.com/smeagol44/MKMSZ-Decomp/issues/68) holds no
active claim for these PRs. The second Omega VII wave released all its
claims there. Its last open items, 80003700 and 80084C44, are covered above.

## What the next campaign should know

Actionable, in this order of cost:

1. **80084C44** (292 bytes). Find a writer that sets a marker record
   active, then the target installed in it, and check the call ABI. The
   [isolated match](../../../experiments/delta5/README.md) already settles code
   generation.
2. **Allocation at 80056420, 80062010 and 8005E1FC.** Each stores through
   a selector or clone result before any test. Apply the
   [Omega XIII method](../omega/13/omega13-lifetime.md): count live and free records
   at the actual call, and follow the consumer past its next wait.
3. **80083694** (1,240 bytes). Needs a real caller and slot and track
   capacities. Both synthetic overruns in
   [edit settings](../omega/08/omega8-edit-space.md) must be answered.
4. **80080ADC and 80082B7C** (1,232 bytes). A shift count valid on every
   path including the retained Fire payload. A new archive scan will not
   settle it.
5. **+6DC live watch.** Only a running image can close aliases and
   computed stores for the player request.

Not actionable without new evidence: another masked Trilogy scan (see
the [handoff](../../omega-handoff.md)), and anything from #118's IDO edit
tables, which all describe functions that now match.

## Verification

| Check | Result |
|---|---|
| Production inputs | Unchanged. No `src`, `config`, linker, digest or census file is edited, so no ROM build was required |
| Stock reads | The two new store sites, function starts and sizes were read from the clean ROM (`9c18254a…ffc6`) with a small local decoder |
| Links and anchors | Every relative link in the four new or recovered documents resolves |
| Archive scanner and PS1 comparison | **Not run.** Private inputs unavailable |

Results of `make test`, the tracker checks, the dashboard check and the
two experiment checks are recorded in the PR description, with the
revision tested.

**Tracker:** holds panel gains five annotated holds. No metric impact:
2,253 exact functions and 721,472 of 811,908 bytes are unchanged.
