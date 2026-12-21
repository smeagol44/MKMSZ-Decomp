# Task 4 · Pickup manager, engine reconstruction and matching experiments

Against [Task 3](https://github.com/smeagol44/MKMSZ-Decomp/commit/448f2c3e66eea4378ec40e4fe461361112d44ee5), all 184 previous scope/name/hash records survive. The net gain is **121 matching functions and 15,376 bytes**. The [manifest](../../../config/functions.tsv) and [compiled hashes](../../../config/matches.sha256) distinguish maintained matches from trials. The scope is USA Rev. 0.

| Work | New matches | Bytes |
|---|---:|---:|
| Review and rewrite of pending Task 3 drafts | 71 | 5,224 |
| Action, actor, controller I/O and panel groups | 45 | 6,928 |
| Deque operations beyond the pending front pop | 4 | 512 |
| Pickup manager | 1 | 2,712 |
| Total now maintained | 305 | 29,500 |

The 305 functions cover **3.6334% of 811,908 mapped CPU bytes**. These windows contain alignment and uncertain material. Of the 805,904 bytes reached by static flow including weak roots, 29,472 match (3.6570%). The other 28 matching bytes are outside that traversal. Neither measure estimates the fraction of all original game functions. See the [production breakdown](../../../README.md) for assembly and binary passthrough.

## Reproduce without gameplay execution

Follow [setup](../../../README.md) and the [external pins](../../research/sources.md). Set ROM and PS1 to the local clean z64 and unpacked-files ZIP. Supply the research checkouts only for the corresponding commands. The m2c checkout needs its submodules and graphviz. Keep generated files in ignored build directories.

```sh
make test
make matrix
make verify
make census GHIDRA=../MKMSZ-Ghidra
python3 tools/progress.py --census
python3 tools/units.py
python3 tools/divergence.py "$ROM"
make wiki WIKI=../MKMSZ-Randomizer.wiki
make record-pairs
make sdk ULTRA=../ultralib
make benchmark M2C=../m2c
make tune-manager PERMUTER=../decomp-permuter
```

The 16 MiB assembly-first and mixed images both pass cmp against the input and have SHA-256 `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`. O2 is the build profile. The matrix ends with O3 intermediates, so run the mixed build again before inspecting ELF files. A clean checkout passed 41 tests. No emulator automation or gameplay validation ran for this milestone. The [manual protocol](../../research/runtime.md) separates pending lifecycle questions from identity checks.

## Why the manager matches

The [manager](../../../src/n64/resident/inventory/manager.c) at 80038ACC now occupies its complete 2,712-byte interval through 80039564 exclusive. Its SHA-256 is `58f3484c61571286864f24f8cf90b0c6ab31c9633a6549b2c2b36c01c7ab72ee`. No instruction patches, hand-coded registers or stack padding were needed.

* The 496-byte frame contains a **384-byte** batch, correcting the earlier 432-byte description. Each of 24 indices needs two pointers, two halfwords and a word. The arrays begin at SP+10, +70, +A0, +100 and +160 in hex. The full-inventory sound uses +194. Two different base lifetimes for SP+10 spill to +19C and +1A4. The saved-register area starts at +1C8. Unreferenced space does not establish extra fields.
* Moving base creation after rate setup and scoping the setup and scan pointers independently preserves the record base in s7. Direct indexing eliminates an extra record cursor. The scan keeps a one-based comparison in s3. Repeated axis comparisons after shifting preserve the original signed branches. Pickup reach still tests a strict vertical interval and the two horizontal thresholds.
* Keep the one-based selection through inventory checks and resource release. Convert to a zero-based index before restoring the controller. Reload kind after the indirect call. Kinds 2 and 3 bypass capacity and release the actor. Kind 4 can award at capacity and normally retains resources. The post-call kind governs the collected flag.
* Representative word distances along the manual search were 212, 182, 141, 60, 47, 2 and 0. Matching the frame alone left 182 edits in an early trial. The late code-generation differences were at 80039100 and 8003943C. Reusing the scan pointer in both animation loops makes each site reload SP+1A4 instead of recomputing SP+10.

The [finite experiment](../../../experiments/manager.json) exercises seven binary choices around the final source. Two of 128 variants match. Reproduce the last two differences directly with the external decomp-permuter parser.

```sh
python3 tools/tune.py "$ROM" ../decomp-permuter experiments/manager.json pickup_manager --export-seed 96
python3 tools/divergence.py "$ROM" --trial pickup_manager build/tuning/manager.96.c
```

Inspect build/diagnostics/pickup_manager.json. The [block tool](../../../tools/divergence.py) aligns opcode sequences monotonically, retaining direct call destinations. Each changed pair or gap has a first different word index, word distance and opcode distance. It computes integer register live-ins to a fixed point with separate taken-only slots and approximate o32 call effects. Direct SP references are grouped by displacement. Mixed store/load registers and repeated references suggest spills. These are diagnostics. Indirect successors, arguments, aliases, FPU state and variable identities are incomplete. Only exact linked bytes count.

## Pickup and engine status

The 25-entry pickup panel is now **24/25, 5,876/6,404 bytes (91.76%)**. All 19 scoped callbacks, three Fire children, Temple Map and the ordinary manager match. This panel excludes transitive engine dependencies. The Amulet at 800490CC still emits 520 of 528 bytes. A separate resume pointer after saving the entry fixes the final context sequence. The remaining 19 edits include the second player-controller load, the branch-likely distance calculation and swapped saved registers. Disabling CSE across skipped blocks helps the reload but cannot establish original flags. Register-pinning experiments were excluded from the maintained source.

The [action sequences](../../../src/n64/resident/combat/action_sequences.c) use the same five-wait latch with different arguments in three adjacent 252-byte routines. The [actor lifecycle](../../../src/n64/resident/mixed/actor_lifecycle.c) includes attachment teardown, palette selection, stream stepping and child argument handoff. The two attachment paths differ in the render-bit check before texture release. The [controller I/O wrappers](../../../src/n64/resident/mixed/controller_io.c) expose distinct first-port status bytes and class 0500 process replacement. The [message panels](../../../src/n64/resident/ui/message_panels.c) retain the original repeated calls. Factoring the background calls into an inline helper changed register allocation. The compiler verified 130 functions in 39 contiguous GCC groups using combined assembly and final linked slices. Source groups are organizational choices. Historical object boundaries remain uncertain.

The [deque](../../../src/n64/resident/runtime/deque.c) matches both push operations, removal and both pops. The new back pop was previously only a post-return proposal. The adjacent stride initializer remains a trial. A [host test](../../../tests/matching/deque_host.c) compares the C with an independent array model over 9,216 operations starting with 0–8 nodes and checks nested mask writes. This tests host behavior with simulated mask calls. It cannot establish hardware interrupt behavior.

Eleven nonmatches cover 2,884 original bytes, all retained as generated assembly. The other trials are the controller pool initializer and clone, texture acquire/release, palette acquire, actor insertion, visibility, text width and the audio tick. A flag sweep found that -fno-expensive-optimizations reduces texture acquisition from 14 edits to one at 8001C3CC (v0 versus a3 as the shift source). Use `make panel` for the individual flag trials. The pool initializer still has a redundant counter, and clone has a different null branch and allocation order. No unit-wide flag change was justified.

## Scaling and holdout

The [benchmark](../../../tools/benchmark.py) keeps the [879 historical extents](../../../config/queue_task2.tsv) fixed. It rejects baseline score drift and checks the assembly against the clean ROM. It retains every baseline win and tries extra candidates only for failures. The split hashes ordered major opcodes with SPECIAL suboperations and assigns roughly a third of shapes to validation. Identical shapes cannot cross folds. Related code with different shapes can. Task 3 had evaluated the full baseline. The holdout is for the incremental rules, and is no longer unseen for future tuning.

| Original bytes | N | Baseline exact | Enhanced exact | Matching bytes before → after | Extra compile attempts | Held-out before → after |
|---|---:|---:|---:|---:|---:|---:|
| 16–64 | 208 | 92 (44.2%) | 114 (54.8%) | 3,636 → 4,668 | 356 | 40 → 48 of 81 |
| 68–128 | 229 | 47 (20.5%) | 93 (40.6%) | 4,260 → 8,944 | 626 | 13 → 32 of 74 |
| 132–256 | 238 | 8 (3.4%) | 54 (22.7%) | 1,300 → 9,696 | 982 | 2 → 16 of 87 |
| 260–512 | 204 | 1 (0.5%) | 17 (8.3%) | 340 → 5,488 | 1,056 | 0 → 6 of 64 |
| All | 879 | 148 (16.8%) | 278 (31.6%) | 9,536 → 28,796 | 3,020 | 55 → 102 of 306 |

Development rose from 93 to 176 of 573. Held-out exact bytes rose from 3,092 to 10,156, including 1,952 large-function bytes. Successfully built cases across both folds rose from 667 to 745. Counts include failures in the denominators and make no extrapolation above 512 bytes. The manager required manual reconstruction outside this benchmark.

First additional successes came from symbolic LUI and signed low-part reconstruction before m2c (94), supplying shared actor/controller fields and direct callee signatures (26), combined pointer and symbol repair (8), byte-based indexing (1) and signed comparison (1). These are first wins in a fixed order, not independent effect sizes. All 130 new wins used GCC O2. The extra IDO and overwritten-store trials produced no first wins. Inputs are generated locally, and exact drafts can still have incorrect types or misleading source expressions.

With six workers the baseline took 93.4 seconds wall time and 455 seconds combined user/system CPU. The initial additional pass took 65.2 seconds wall time and 318 seconds CPU. No per-function hand edits were made during scoring. Source review and matching the manager were separate manual work. The frozen first validation pass produced SHA-256 `b7c6f554cdf3ea088335b347a7dc98b7ec64bf3605b79cd83cf38098a47afa42` for all.tsv. Subsequent source review added typed fields. Only the still-unmatched 8004D05C changed score, from 21 to 11. The final clean four-worker run reproduced the same exact sets in 106.84 seconds for the additional pass.

* build/batch/scores.tsv has SHA-256 `ba4d69272c4ad19e3b4256cff6cdee20905878b9535f6575f93ecda3ac569e7c`.
* build/bench/all.tsv has SHA-256 `1ee1ba31ab4c89234dd3c06939bfc4678c4f2cf8dd60be126dd71a2749ebcca8`.
* build/bench/review.tsv ranks open extents by exactness, neighboring work, distance and calls. All 148 baseline hits and 52 of the 130 extra hits are now maintained. **78 exact drafts covering 11,664 bytes await review** among 667 current queue entries. One is a library signature. Do not add draft bytes to reported coverage.

## Census and platform evidence

The [snapshot](../../../config/census.json) retains 2,495 scoped proposals. There are 381 confirmed roots (377 reviewed extents and four system starts), 1,139 direct/documented, 610 address-derived and 365 post-return candidates. Reviewed extents cover 48,620 bytes. Confirmed-root flow including shared words is 50,540 bytes. The independently partitioned static-flow total remains 805,904. The 380 shared bytes, 140 indirect calls and two Fortress labels at 802EFDB0 and 802EF30C remain open. Weakly reached words, detached returns and alignment candidates cannot simply be assigned to functions.

[Scheduled argument recovery](../../../tools/census.py) finds 582 of 732 direct clone calls, preserving all previous 284. It recognizes 247 scoped destinations versus 161 previously. It tracks a short straight-line constant chain and delay slot, rejecting crossed transfers, clobbered definitions and alternate direct entries. At 64 sites the class remains dynamic. These are process entry arguments, not proof that an indirect call always resolves to one address.

The [SDK probes](../../../tools/sdk.py) compare local ultralib builds with relocation fields masked. Tests of 56 units yield 68 unique associations for both H and I, 41 for J and 39 each for K and L. The I manifest adds 53 extents and 15,332 bytes, including controller query, PFS, VI and timer code. The current/next framebuffer probes collide at 8008A850. SI/PI access routines have multiple possible locations. Exclude both kinds of ambiguity. This is evidence of SDK family similarity, without establishing a single release or contributing any matching C.

The [record audit](../../../tools/record_pairs.py) finds a unique table per PS1 overlay by all ten non-pointer words of each of 96 ordered records. Of 19 scoped callback pairs, ten agree at every word after mapping two known JAL destinations. Nine have corroborated record roles only. Fire dispatch 800386C4 ↔ 800545A4 and key/crystal handling 80038770 ↔ 80054654 independently support two refined pairs absent from the initial 853. The data cannot prove identical side effects.

Bridge stage setup 802ECE78 ↔ 801310C0 is a new structural correspondence outside that candidate list. Both contain 15 clone calls. At 802ED374 and 801315DC, they launch the corresponding manager with class 15 hex, count 10 and tables 802F1EA8 and 80136780. N64 stores arguments at +6F4/+6F8 and PS1 at +3F4/+3F8. Immediately after the corresponding stride-eight loop, N64 calls 802ED530 at 802ECFE4. PS1 falls through to the next global load at 80131218. The setup bodies contain 26 versus 25 direct calls. There is no evidence for a paired standalone PS1 reset there. Whether PS1 reloads or clears records elsewhere remains unobserved.
