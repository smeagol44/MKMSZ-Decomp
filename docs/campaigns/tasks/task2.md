# Task 2 · Scoped code census and pickups

This milestone adds **47 byte-identical functions and 4,492 bytes** over the merged baseline at 1d6c605. See the [function manifest](../../../config/functions.tsv), [reviewed hashes](../../../config/matches.sha256) and [ROM accounting](../../../README.md). The ROM builds contain zero nonmatching C substitutions.

## Reproduce

Use the [setup instructions](../../../README.md), [source revisions](../../research/sources.md) and [PS1 input format](../../research/ports.md). The research requirements are needed for the comparisons. All repository paths below are local read-only inputs. Omit GHIDRA to run without private metadata. Use separate invocations when switching optimization levels because the matrix leaves the per-function ELF directory at O3.

```sh
export ROM=/absolute/path/to/MKMSZ.z64
export PS1=/absolute/path/to/MKMSZ_PS1.zip
export MYTH=../MythologyKombat
make test
make matrix
make traces GHIDRA=../MKMSZ-Ghidra
make wiki WIKI=../MKMSZ-Randomizer.wiki
make sdk ULTRA=../ultralib
make analyzer PSX=../psxrecomp CORE=../mips-recomp-core
make refine
make panel
make drafts M2C=../m2c
make tune PERMUTER=../decomp-permuter
```

For the N64 alone, run `make audit`. Both audit and traces run both full builds, compare each image with the authenticated input, and check the regenerated [census snapshot](../../../config/census.json). The 19 ROM-free tests check linked hashes, synthetic overlays, compiler fallback, flow, signatures, group linking and report consistency. CI cannot establish ROM identity. All TSV reports described below are regenerated under build/. Intervals exclude the end and addresses are hexadecimal.

## What counts as a function?

Each root is a pair of scope and address. The same stage address may refer to eight different bodies. The census records **98 reviewed function extents** covering 10,264 bytes. Of these, 83 have exact linked C and 15 have unique relocation-masked libultra I signature matches on the tested panel. The latter are signature-supported boundaries with weaker evidence than an exact C match. Run `make sdk` to regenerate that evidence. Four more confirmed roots are startup 80000400, resident entry 80000450, exception preamble 80095DD0 and handler 80095DE0. They are counted separately from the 98.

| Scope | Confirmed roots including system | Inferred roots | Mapped bytes | Flow union |
|---|---:|---:|---:|---:|
| Resident | 91 | 2,143 | 622,192 | 619,152 |
| Temple | 1 | 27 | 18,976 | 18,748 |
| Wind | 2 | 49 | 36,352 | 35,772 |
| Water | 1 | 23 | 23,284 | 22,828 |
| Earth | 2 | 47 | 34,532 | 34,164 |
| Prison | 0 | 31 | 21,436 | 21,020 |
| Fire | 4 | 17 | 17,048 | 16,620 |
| Bridge | 1 | 34 | 20,432 | 20,180 |
| Fortress | 0 | 23 | 17,656 | 17,424 |
| **Total** | **102** | **2,394** | **811,908** | **805,908** |

[The walker](../../../tools/census.py) emits entries.tsv with evidence, discontiguous ranges and open edges. The 2,394 proposals comprise 1,169 direct-call, documented or nonmatching entries, 853 address or pointer candidates including overlay starts, and 372 post-return candidates. A weaker seed cannot split a body already reached from stronger evidence. No frame-only candidate survived. A call target alone cannot prove the end of a function. The 2,496 roots are a review list. Only 208 roots and 32,776 bytes are connected by following direct calls from the confirmed set, which omits the scheduler's indirect dispatch.

* flow.tsv distinguishes always-executed slots from taken-only branch-likely slots, direct calls, jumps, traps and exception returns. A separately targeted slot can also enter the worklist. There are 140 indirect call edges, three possible tail calls, two cross-boundary branches, two fallthrough boundaries and one unresolved register jump at 800963F8. Edge counts are by owner.
* switches.tsv lists 43 indexed jumps. The checks cover index scaling, bounds and destination ranges, with explicit handling for hoisted bases and limits. The player and IRQ vectors have observed lengths 25 and 9. Their valid input sets remain open. The two fixed trampoline jumps are separate.
* ownership.tsv counts the shared intervals 8008461C–80084628 and 80096594–80096710 once, totaling 392 bytes. Some proposed sharing may reflect an internal entry. Of the flow union, 423,496 bytes have only weak owners. Static traversal can overcount data or infeasible paths and miss indirect entries and detached code.
* The remaining 6,000 bytes comprise 4,748 in detached restore/return sequences, 1,220 unowned zeros, 20 startup alignment bytes and three unresolved words at 8007E3E0, 800818D8 and 80088BD8. An exact example of a detached epilogue is 800285F8–80028610 after the infinite loop in func_80028564. Its 24 bytes count in the mapped measure only. We cannot yet rule out embedded data or executable material outside the mapped cuts. RSP code and package data remain outside the CPU metric.

The optional [Ghidra adapter](../../../tools/metadata.py) checks 264 labels. Independent discovery agreed with 197 of 199 function starts. See ghidra_review.json for Fortress 802EF30C and 802EFDB0. Each points at a frame adjustment eight bytes after a materialized address, 802EF304 and 802EFDA8 respectively. Each earlier pair loads a value used by the body. Review the earlier starts before adopting either label as a boundary. The external project remains unchanged.

## Pickup paths

[Stage setup](../../../tools/pickups.py) checks the clone call, class, pointer materialization and both paths of each conditional count against the original. All eight pass the count and list through controller +6F4 and +6F8 to 80038ACC. Fire uses class 19 hex, the others 15 hex. The [catalog](../../../config/pickups.tsv) pins the stage and bank mapping. Each selected outer offset must point inside its package beyond the selector table. See pickups.tsv for individual ROM positions, clone call sites, selectors and callback scopes.

| Stage | Ordinary | Native count | Other records |
|---|---:|---:|---|
| Temple | 4 | 4 or 7 | Three type 8, item 36 + index |
| Wind | 6 | 6 or 9 | Three type 8, item 39 + index |
| Water | 9 | 9 | |
| Earth | 20 | 20 or 23 | Three type 8, item 44 + index |
| Prison | 10 | 10 | |
| Fire | 16 | 19 | Three type 4 scripts at zero-based indices 3–5 |
| Bridge | 10 | 10 | |
| Fortress | 9 | 9 | |

The [canonical Wiki](https://github.com/smeagol44/MKMSZ-Randomizer/wiki) Stage-Catalog pages at the [pinned revision](../../research/sources.md) agree on all twelve words for each of 84 ordinary records. Fire's ordinary rows are interleaved. The three extended counts activate when the signed halfword at 802E7DC8 is nonpositive. The Wiki's Lifecycle-Static-Closure-v05 identifies the difficulty carrier. All **96** distinct records have zero initial collected state. No randomized placements, extra inventory boxes or persistence patches are applied.

### From record to award

1. [The manager](../../../src/n64/resident/inventory/manager.c) skips collected entries, acquires texture and palette resources and constructs an actor. The 30-hex-byte working record holds fixed-point coordinates at +00/+04/+08, layer +0C, kind +10, parameter +14, callback +18, dimensions +1C/+20 (signed low halves), selector +24, presentation pointer +28 and collected word +2C. Palette source is presentation + 4. The selector indexes a word in the bank. Its value is a byte offset from that same bank. The manager retains per-record texture, palette, actor, timer and stream across yields.
2. The parameter's 8000 bit hides an actor until cleared. On reveal the actor receives the current record position. Interaction requires player action 303, input mask 2, a strict vertical interval and an inclusive horizontal limit of 7E00 in front or 2C00 behind. The first eligible entry sets a one-based pending index and requests action 16 hex. Dispatch at 80028FA4 via 8009FA18 selects 80029D0C. The manager checks action 30C, pixel deltas strictly below 128 on each axis and facing-dependent actor edges. Cancellation and the post-interaction wait are separate paths.
3. [Inventory insertion](../../../src/n64/resident/inventory/inventory.c) writes the first of ten slots equal to -1 and returns success, or zero when full. For ordinary items the manager tests capacity before calling the award. At capacity it plays the full sound and retains the pickup. Kinds 2 and 3 still dispatch and are consumed. Kind 4 dispatches even at capacity and stays available. For consumed items removal and texture/palette release precede the callback. The manager masks off 8000 in the argument, reloads kind after the indirect call and conditionally writes +2C at 80039418.
4. See [resident rewards](../../../src/n64/resident/inventory/rewards.c), [common items](../../../src/n64/resident/inventory/pickups.c), [stage awards](../../../src/n64/multi_scope/awards.c) and [Fire scripts](../../../src/n64/overlays/fire/fire.c). The shared key routine at 80038770 uses stage-specific IDs and flags. Fire dispatch checks a bit before cloning one of three children. Matching code also covers masked controller lookup and removal, waiting and exit. [Controller cloning](../../../src/n64/resident/mixed/controller.c) itself remains nonmatching.
5. The census checks 19 direct call sites of inventory_insert against known owners. [Two independent paths](../../../src/n64/resident/combat/shinnok_amulet.c) bypass the manager's capacity gate. Temple 802EEC54 checks trigger +18 mask 80, attempts item 13, removes its actor and continues updating the scene. Shinnok's Amulet at 800490CC uses a difficulty-dependent window, input mask 2, a floor test and strict distance below 6E00. It attempts item 35. Both continue even if insertion fails. These call sites do not exhaust possible indirect calls or direct inventory writes.

The **19 distinct record callbacks all match** (1,900 bytes). Include the three Fire children, manager, Temple Map and Amulet for a defined 25-function panel. **22 match, 2,528 of 6,404 bytes (39.4753%)**. The three large entries remain nonmatching. This panel excludes general dependencies. The [manifest](../../../config/functions.tsv) lists the other nine nonmatches including actor preparation, list insertion, controller cloning, visibility, texture acquire/release and palette acquire. The manager emits 2,388 bytes against 2,712, with 474 linked word edits in the stock GCC profile. None of these substitutions is enabled in the ROM.

### Differential tests and limits

[Manager traces](../../../tools/traces/inventory/trace_pickups.py) compare the original N64, the linked C manager with two C actor helpers, and PS1 8005499C. The 321 single-record traces include every row at 0, 9 and 10 occupied slots, reach boundaries, both directions, hidden and collected inputs, failure, cancellation and prolonged interaction. A further 274 traces exercise every native list length, placing the player at each record and stacking records to check first-entry priority. They compare collection flags and verify the N64 live and free lists. The fixtures can reveal records in advance. They do not reproduce the script that reveals them.

N64 runs the original allocation, award, cloning and inventory code and enters the installed player process up to its first six-tick wait. Checks include call arguments, list effects, controller and actor memory, Fire child identity and selected globals. Hooks replace portions of resource handling, binding, rendering, animation, sound and scheduling. PS1 uses translated N64 inputs, synthetic global state, a callback spy and simulated player transition. Its comparison covers selected common fields and ordered effects. It yields once more per active actor during setup. N64 also writes an extra texture mirror at +68 and clears flag 2000 outside kind 3. These differences preclude a timing or layout equivalence claim.

[Isolated C tests](../../../tools/compare_c.py) add 318 checks across eleven routines. [Scripted tests](../../../tools/traces/inventory/trace_special.py) add 20 Map and Amulet checks including capacity, range and trigger changes. They observe calls and selected effects with hooks. Full scene transitions, repeated controller scheduling, resource exhaustion, item persistence across deaths and unload/reload still require full-system validation.

## Cross-platform evidence

[The second pass](../../../tools/refine.py) reuses [MythologyKombat and PSXRecomp](../../research/ports.md) with 1,177 seeds and 2,279 PS1 starts after excluding data. It uses N64 flow ranges and analyzer-sized PS1 bodies. This removes the old first-return and 512-word window limitations for the manager. It shortlists up to 20 candidates by opcode edits, then compares literals, memory operations with field offsets, transfer types and directions, and called targets anchored by the first pass. Inspect refined.tsv for scores and reciprocal margins.

The first 853 candidates include 721 resident pairs and 132 stage pairs. Only resident code was reranked. Of the new 997 candidates, 657 agree with the first pass and 340 are additional. The other 64 resident pairs lack second-pass support. No shared N64 key changed its selected target. Wiki agreement rose from 12/17 to 16/17. The panel is small, known entry addresses participate in discovery, and earlier matches inform the call score. Agreement cannot estimate general precision.

| Previously missed N64 | PS1 | Score | Evidence |
|---|---|---:|---|
| 80038ACC | 8005499C | 0.8250 | Nine shared calls and bounded manager traces |
| 80071500 | 8003955C | 0.9003 | Enemy command candidate, one shared call |
| 800719F0 | 80039A3C | 0.7641 | Parameters candidate, two shared calls |
| 80071B20 | 80039B50 | 0.8564 | Construction candidate, six shared calls |
| 80074084 | 8004AEEC | 0.6276 | First choice below threshold, tested divergence |

[Port checks](../../../tools/port_checks.py) independently validate eight additional actor boundary pairs, 8003147C through 80031540 against 8004367C through 8004374C. The EDGES list gives each exact mapping. Across 320 cases both sides satisfy the arithmetic oracle for pixel and fixed variants. For text width the two original routines agree on all 384 ASCII cases. All 384 high-bit cases diverge on the synthetic width table, as predicted by signed N64 and unsigned PS1 indexing. A corresponding routine can require distinct C semantics. The prior 3,332 inventory and 65,536 animation checks also pass.

## Compiler and workflow measurements

* Assigned GCC 2.7.2 and IDO 5.3 profiles yield 22/95 at O1, 83/95 at O2 and 75/95 at O3. On the five IDO sources, IDO matches four and GCC zero. The remaining WESS tick routine takes four word edits with IDO and 29 with GCC.
* [The flag panel](../../../tools/panel.py) records relocated word edit distance, sizes and relocation counts. Of 90 GCC functions, MIPS III and MIPS II each match 79. MIPS I matches 51. Disabling the first scheduling pass gives 56, the second 42 and strength reduction 74. No variant adds an exact result. This panel cannot distinguish the original MIPS II/III choice.
* [Finite permutation](../../../tools/tune.py) uses decomp-permuter's external parser on [a bounded template](../../../experiments/resources.c). Across 32 seeds and two linked comparisons per seed, palette_new went from eight edits to zero at seed 3. This reproduces a match already counted. palette_acquire improved from 36 to 34 edits at seed 8. Search results stay in build/tuning/.
* [The queue](../../../tools/queue_c.py) prioritizes direct targets adjacent to reconstructed units. It excludes shared, open, fragmented and already attempted bodies, limiting sizes to 16–512 bytes. It produced 879 leads and ten successful m2c invocations in the default batch. Drafts need manual ABI review. Following the second argument of 8002FE54 through its signed index and both setup callers resolved two wrappers. Mask operand order and the decrement location resolved the remaining linked differences for controller removal.
* [Grouped linking](../../../tools/units.py) checks 52 functions in 13 contiguous groups, including the three controllers at 80028488–80028610. Each group is assembled and relocated together in source order. Every address, extent and hash agrees. This establishes compatible order and linkage. Original object boundaries remain unknown. The mixed ROM retains per-symbol placement and fail-closed comparison.
