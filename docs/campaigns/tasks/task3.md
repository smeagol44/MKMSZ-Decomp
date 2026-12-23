# Task 3 · Engine, pickup lifecycle and compiler sweep

The baseline is [f7890df](https://github.com/smeagol44/MKMSZ-Decomp/commit/f7890df443cfff9e2aceb64859a34261052dafe0). All 83 previous function hashes are preserved. Another **101 functions and 7,304 bytes** match, including two formerly nonmatching functions (Temple Map and actor preparation). See the [manifest](../../../config/functions.tsv), [hashes](../../../config/matches.sha256), [ROM accounting](../../../README.md) and [next assignment](../../roadmap.md). Addresses and names describe the USA Rev. 0 binary. C names and field types are working reconstructions unless independently established.

## Reproduction

Follow [setup](../../../README.md) and [Task 2](task2.md) for the PS1 files, Ghidra and Wiki exports, MythologyKombat and analyzer. The optional research tools use the [pinned external revisions](../../research/sources.md). Supply a local m2c checkout with its submodules and Python graphviz (tested with 0.21). The finite searches use the external decomp-permuter parser. No compiler output, game data or generated drafts belong in git.

```sh
export ROM=/absolute/path/to/MKMSZ.z64
export PS1=/absolute/path/to/MKMSZ_PS1.zip
make test
make matrix
make traces
make census GHIDRA=../MKMSZ-Ghidra
make wiki WIKI=../MKMSZ-Randomizer.wiki
make refine MYTH=../MythologyKombat
make panel
make batch M2C=../m2c
make tune-texture PERMUTER=../decomp-permuter
make tune-manager PERMUTER=../decomp-permuter
```

The matrix ends at O3. Rebuild at O2 with `make traces` before using the per-function ELFs. Both full images compare equal to the 16,777,216-byte original by `cmp` and SHA-256 `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`. The ROM-free tests verify linked C hashes and the four maintained context ranges without publishing an image.

## Boundaries and denominators

| Measure | Result |
|---|---:|
| Exact C among attempted functions | 184 / 195 |
| Mapped CPU coverage | 14,124 / 811,908 bytes (1.7396%) |
| Within provisional static flow | 14,096 / 805,904 bytes (1.7491%) |
| Reviewed function extents | 203 covering 17,912 bytes |
| Other system roots | 4 |
| Direct, documented or process entries | 1,226 |
| Address candidates | 694 |
| Post-return candidates | 368 |

The [snapshot](../../../config/census.json) covers resident code and eight independently scoped overlays. The 203 extents include 184 C matches, 15 SDK signatures and four assembly primitives. The 2,495 roots include 2,288 provisional candidates. Shared bytes count once. No all-game function denominator is established. Static flow includes 316,636 weakly attributed bytes. It excludes startup alignment (20), detached epilogues (4,748), zero candidates (1,220), candidate delay-slot copies (12) and a detached IDO duplicate (4). Twenty-eight matching bytes fall outside traversed flow. Unmapped code, embedded data and alternative entries remain possible.

* `build/process_entries.tsv` records 284 direct clone calls with a contiguous LUI/ADDIU pair in a1 and immediate a0 in the delay slot, giving 161 scoped targets. In Fortress, the calls at 802EF29C and 802EF2AC pass class 15 hex and entries 802EFDA8 and 802EF304. Both read globals before the frame allocation. The Ghidra labels at 802EFDB0 and 802EF30C remain in the discrepancy report. The upstream export is unchanged. The independent start agreement is 197/199.
* `build/post_return.tsv` records body size, calls, returns, shared bytes and open edges. Of 368 roots, 233 make calls, 351 reach a return and 17 have open edges. These properties can overlap. In the IDO queue routine at 800845D0, the taken branch sets t9 in its delay slot and skips an identical instruction at 80084618. The full 88-byte match removes one spurious post-return root and 12 bytes of apparent sharing. `build/slot_copies.tsv` identifies similar skipped loads at 8007E3E0, 800818D8 and 80088BD8 using identical delay slots, branch targets and common ownership. Those remain hypotheses.
* The exception helper at 80096344 saves RA in s2 and returns through s2 at 800963F8 after possible nested calls. The 380-byte shared range [80096594,80096710) retains two owners. All 140 JALR sites remain in the static report. The manager trace checks the return address 800393D4 for the indirect award at 800393CC. Its 19 scoped stock targets do not close the general indirect-call problem.

## Pickup paths and process lifetime

The [25-entry panel](../../../tools/progress.py) now has **23 exact functions covering 3,164 / 6,404 bytes**. It includes 19 record callbacks (all 1,900 bytes exact), three Fire children, the manager and two direct rewards. The separate eight stage reset functions match all 440 bytes. General engine dependencies are outside both panels.

| Entry | Original | Emitted O2 | Linked word edits |
|---|---:|---:|---:|
| Temple Map 802EEC54 | 636 | 636 | 0 |
| Manager 80038ACC | 2,712 | 2,576 | 212 |
| Amulet 800490CC | 528 | 520 | 27 |
| Pool initialization 80028280 | 140 | 148 | 5 |
| Clone 8002830C | 252 | 260 | 63 |
| Scheduler 80028610 | 388 | 388 | 0 |
| Descriptor binder 8001BDA0 | 464 | 464 | 0 |

The [manager](../../../src/n64/resident/inventory/manager.c) now uses a pointer to a local batch, repeated controller reads after calls, a one-based pending index and explicit signed position comparisons. Its 432 bytes of arrays describe 24 actor pointers, texture IDs, timers, streams and palette IDs. The manager improved from 474 edits in Task 2. A 128-seed [search](../../../experiments/manager.json) measured a 488-byte frame for every candidate against 496 in the original. Comparing shifted coordinates directly removed four edits. A smaller edit distance does not establish the original variable declarations or stack layout. The unknowns include spills, the reach checks and the lifetime of selected records across yields.

[Temple Map](../../../src/n64/overlays/temple/temple_map.c) and [Amulet](../../../src/n64/resident/combat/shinnok_amulet.c) bypass the ordinary callback table. Map required recovering the palette offset temporary, selector indirection and phase test. It attempts item 13 and releases the actor even when insertion fails. The Amulet window uses difficulty, input, horizontal separation and floor status. On success it requests 16 hex, attempts item 23 hex and transfers to 8004903C. Narrow stored flags improved allocation, but the emitted s1/s2 choices, controller reload and final context setup still differ. Both nonmatching entries remain generated assembly in the build.

[Controller dispatch](../../../src/n64/resident/mixed/controller.c) uses a signed halfword wait. Modes below three subtract one plus extra ticks, wake on nonpositive results and clear saved entries before switching. Higher modes restrict wakeups to class 04xx at zero. A process may recycle itself on exit. The [assembly](../../../asm/context.s) preserves the actual switch, resume, save and restart sequences. The 344 bytes are maintained assembly, never credited to C. The [fixture](../../../tools/lifecycle.py) checks 65 pool links, class and countdown, saved continuation, register restoration, list membership, live count and reuse. A synthetic child waits two ticks then exits. Four scenarios run with original code and again with the oversized C init/clone trials separately linked into spare fixture RAM. The latter never enter a ROM.

[Pickup traces](../../../tools/traces/inventory/trace_pickups.py) run the N64 descriptor binder and more player setup calls, including 8002B74C in original code. There are 321 individual and 274 stage-batch comparisons of N64, trial C and PS1 behavior. Another 192 N64 comparisons exercise native texture and palette paths. Reusable Fire scripts retain resources. The low-level upload, some animation and visibility work, manager scheduling and the PS1 award hook remain simulated. The 20 direct reward cases and 318 N64 comparisons also passed. Use the [full-system protocol](../../research/runtime.md) to investigate persistence. No full gameplay replay has been performed.

## Cross-platform results

[Scoped reset addresses](../../../config/resets.tsv) include PS1 overlay hashes. Each platform was checked against the expected write locations, widths, values and descending collected-word clear order over four seeds. All 32 N64 and 28 PS1 cases passed. Prison re-hides record 2 and Fortress re-hides 0–2. Five pairs had appeared in the original candidate report. **Water 802F2404 ↔ 80136C88 and Fire 802F0F34 ↔ 801357AC** add two pairs beyond it. Bridge remains unpaired. Matching these writes does not establish when an overlay is reloaded.

Rerunning the MythologyKombat and analyzer comparison reproduced the original 721 resident and 132 stage candidates. The refined resident pass reported 997 candidates, 657 in common and 16 Wiki agreements without a conflict. Keep these candidate counts separate from behavioral evidence. The existing paired tests passed 3,332 inventory, 65,536 animation-period, 320 actor-boundary and 768 text cases. See [Task 2](task2.md) for the text differences.

## Scaling the workflow

The [frozen queue](../../../config/queue_task2.tsv) contains the previous 879 scoped entries and 148,676 bytes. The [sweep](../../../tools/batch.py) exports original instructions locally, runs m2c, rejects unsupported macros and links each candidate at its actual address. The score is Levenshtein distance over relocated 32-bit words. The following counts are cumulative across compiler profiles.

| Trials | Compiled at least once | Exact candidates | Exact candidate bytes |
|---|---:|---:|---:|
| GCC 2.7.2 O2/O3 and IDO 5.3 O2 | 451 | 132 | 8,468 |
| Retry ambiguous void-pointer loads with another indirection | 667 | 133 | 8,572 |
| Also symbolize cast RAM addresses and relocate | 667 | 148 | 9,536 |

| Original size | Trials | Exact | Rate |
|---|---:|---:|---:|
| 16–64 | 208 | 92 | 44.2% |
| 68–128 | 229 | 47 | 20.5% |
| 132–256 | 238 | 8 | 3.4% |
| 260–512 | 204 | 1 | 0.5% |

Seven m2c errors, 34 unsupported cases, 171 build failures and 519 compiled differences account for the other 731. Two runs gave SHA-256 `ba4d69272c4ad19e3b4256cff6cdee20905878b9535f6575f93ecda3ac569e7c` for `build/batch/scores.tsv`. The symbol transform gained 15 exact hits. The pointer heuristic gained 216 compilable cases but just one additional exact hit. Neither heuristic proves an ABI. Review argument widths, memory accesses and all branch paths against the original before promotion.

The current queue excludes attempted functions and maintained context assembly. It has 786 bounded targets. Run `make triage` after changing the manifest to intersect existing scores with the current scope, start and length. The [review list](../../../tools/triage.py) ranks exact trials, links to current units, normalized edit distance and call count. Of the frozen entries, 89 are now matching C, 77 of which also had an exact sweep result. **71 exact drafts still await review.** No draft is automatically included in the mixed build.

The 195-function matrix produced 72 exact matches at O1, 184 at O2 and 160 at O3. At O2 the GCC profile matches 167/177 and IDO matches 17/18. MIPS II also matches 167 GCC functions. MIPS I gives 122, disabling first or second scheduling gives 127 or 97, and disabling strength reduction gives 162. No alternate flag profile adds an exact body. The [texture search](../../../experiments/texture.c) tested 72 seeds and stalled at 14 edits. Each finite search replaces the local tuning report. Preserve it before running another.

The [GCC group check](../../../tools/units.py) verifies 90 functions in 23 contiguous groups, including ten controllers from 80028408 through 800288D8 exclusive. Five multi-function IDO units are assembled and relocated as complete objects. The linker verifies boundaries at O2 and reports moved symbols under other profiles. O3 reorders the group starting at 8007DE44. Matching a contiguous run strengthens boundary evidence but does not recover historical source file names or prove original translation-unit membership.
