# Task 5 · Scaling the matching search

## What entered the build

Against [merged Task 4](https://github.com/smeagol44/MKMSZ-Decomp/commit/25de2e59cffc69e6a1bc1ed6d121e4f5ea26479d), **92 additional functions and 17,396 bytes** match. The first 305 scope/name/hash records are unchanged. The [manifest](../../../config/functions.tsv) now contains 397 matches and six nonmatches. One match uses explicit GCC register bindings. The other 396 account for 46,368 bytes.

| Reviewed additions | Functions | Bytes |
|---|---:|---:|
| [Task 4 backlog](../../../experiments/task4_review.tsv) | 78 | 11,664 |
| Texture acquisition, release and palette acquisition | 3 | 856 |
| Controller pool initialization and Shinnok's Amulet | 2 | 668 |
| Child process at 80047318, three large address-derived routines and timed panels at 80079510 | 5 | 3,144 |
| Further decision and combat routines after context changes | 4 | 1,064 |

The O1/O2/O3 matrix produced 119/397/354 exact functions out of 403. O2 is the maintained build. The 49 contiguous GCC groups also passed joint assembly, symbol extent and digest checks. The 16 MiB assembly-first and mixed builds both passed cmp with the original USA Rev. 0 input and SHA-256 `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`. See [production totals](../../../README.md). The 46,896 matching bytes cover **5.7760% of 811,908 mapped CPU bytes**. Static flow reaches 46,868 of them in 805,904 bytes, including weak roots. Neither denominator establishes the number of original functions.

## Reproduce locally

Use [setup](../../../README.md) and [pinned external revisions](../../research/sources.md). Supply a clean ROM via the ROM environment variable. The m2c checkout needs its submodules and the Python graphviz package (tested with 0.21). Only the census label cross-check needs GHIDRA. Keep all generated source, pass dumps, object files, symbol maps and ROM outputs local.

```sh
make test
make matrix
make verify
make coverage GHIDRA=../MKMSZ-Ghidra
python3 tools/progress.py --census
python3 tools/units.py
python3 tools/divergence.py "$ROM"
python3 tools/divergence.py "$ROM" --trial controller_clone_alloc experiments/clone.c
make rtl
make sdk-exact ULTRA=../ultralib
make scale M2C=../m2c JOBS=6
make scale-live M2C=../m2c JOBS=6
```

Use `make benchmark` for the historical queue. Its typed context uses the Task 4 actor header snapshot. The new search reads the current header. The two queues have different eligibility rules and profile order.

## Review and compiler experiments

The 78 outstanding drafts were rewritten into nine units. The review retained the original fields and access widths, separated process entry pointers from direct calls, checked overlay-local link targets and collapsed repeated scheduler restarts into [shared source](../../../src/n64/include/restart.h). A saved-entry array write may alias the controller global. Restart code reloads the pointer afterwards. Some calls pass a second register argument even though the restart assembly only consumes a0. Labels derived from addresses remain descriptive working names. Byte agreement does not uniquely determine the original types.

The decision pair at 800098BC and 800099B0 has adjacent extents and pointers at ROM offsets A4E68 and A4E98. The 800099B0 distance check retains two signed comparisons and a common far path. 800405CC is called at 8000C09C. Both it and 80057D64 (pointer at ROM A1EE8) launch 8003FD30 with a value at controller +680 and the player controller at +684. The 8002ECC0 trial suggests a paired actor reference at +63C, consistent with a signed halfword read at +30. Its post-return boundary remains weak. The maintained field view only declares the observed access. Controller and actor size checks still enforce 720 and 118 hex bytes respectively.

The 584-byte restart path at 80005104, 868-byte decision at 8000A558 and 520-byte action at 8005B000 came from the exploratory tier. Inspect the restart target in 80004FE0 and data pointers at ROM 9B3E0 and A2164 respectively. Their entry sequences, complete control flow and relocated extents were reviewed separately. The 920-byte 80079510 process was two word edits away. A qualified halfword access at 800797D4 preserves address materialization before the input test. This code-generation choice does not establish that the original global had a volatile declaration. The search can now try that change on a recognized address/load pair.

Texture acquisition keeps product, subtraction and alignment as separate expressions. Palette acquisition keeps failure and found exits distinct. Both use normal GCC O2. Texture release walks the storage/busy subobject at +C. Initializing the index and cursor before copying the freed address into the loop bound puts the index assignment in the delay slot. This matched with both address registers constrained, then also with neither constrained. The maintained version uses ordinary C. Nine contiguous functions from 8001C250 through 8001C8D0 exclusive now form one jointly verified group, merging two previous groups. Writing the controller free list as a forward loop lets GCC reverse the induction and remove the extra counter. The last slot is explicitly terminated.

**The pickup entry panel is complete at 25/25 and 6,404/6,404 bytes.** It includes the 19 distinct scoped record callbacks (1,900 bytes), the manager, three Fire processes, Temple map and Amulet. This scope excludes general engine dependencies. The Amulet evaluates both loop conditions after waiting, saves the take flag through the test and reloads the resume controller after the saved-entry write. The special unit uses `-fno-cse-skip-blocks` throughout, including both previously matched functions. GCC local register declarations bind taken, player, ax and px to registers 17, 6, 4 and 5. No generated instructions are edited. This is a constrained reconstruction, with no claim that the original compiler flags or declarations are known.

[RTL diagnostics](../../../tools/rtl.py) run the period cc1 with -da, link the actual output and preserve the pass dumps in build/rtl. The 16-mask experiment keeps this optimization profile fixed. Removing all bindings gives 13 word edits. Mask 13 gives three. Only mask 15 matches. The frame stays 48 bytes and there are 14 stack references in every trial. The global allocator reports ten pseudos without bindings and eight with all four. The exact manager has a 496-byte frame, 33 stack references and 60 global pseudos. The exact panel routine has a 56-byte frame and 49 references. Counts include saves and locals. Inspect .greg, .lreg, .loop, .sched2 and .dbr before inferring spills or delay-slot causes. Schedule sums are compiler estimates, never runtime timings. These dumps and constrained variants are useful for isolating register choices after control flow agrees. The large-function results below do not support using unrestricted register permutations as a general solver.

## Automated search and validation

[The frozen plan](../../../config/frontier_task5.tsv) classifies all 2,495 proposals in the resident program and eight overlays before tuning. It excludes 305 maintained matches, eight system/context entries, six open, three fragmented and one shared extent. Calls through jalr can have unknown destinations with a known continuation. Other unresolved exits are quarantined. This leaves **1,200 bounded extents and 972 weaker leads**, totaling 771,608 bytes. The weak tier separates 608 address-derived and 364 post-return extents. Neither a plausible return nor an exact draft is sufficient evidence for promotion. There is no 512-byte limit.

The [driver](../../../tools/scale.py) exports scoped assembly, collects direct callees and symbolic high/low pairs, and tries raw, repaired, relocated, typed and alternate IDO input. Verified global definitions with supported types feed the shared call context. Field layouts remain analyst-reviewed. Arbitrary signatures, cross-block pointer provenance and indirect call graphs are not inferred reliably. The compiler choice uses the resident library boundary and the draft mode, then tests alternatives. The first raw profile is the baseline. Score is word edit distance after linking. Near misses trigger targeted scheduling, optimization, load qualification, pointer reload and temporary ordering trials. The per-function JSON records attempted profiles, dependencies, globals and file hashes. diff.json aligns blocks and register and stack use. The TSV puts exact results first, then prioritizes normalized distance and dependency count. The driver never writes the manifest or the maintained sources.

Cache keys include scoped input, bytes, relevant prototypes, common types, linker definitions, tools, compiler binaries and dependency versions. Both failures and successes are cached. Missing or changed saved artifacts invalidate a hit. Changing a common header or tool can invalidate all jobs. A declaration change alone can invalidate just callers. Each rerun compares against the previous summary and writes a gains/losses TSV. Run one sweep at a time per build directory. Frozen and live summaries have different names but share per-address scratch files. Keep the inputs stable throughout a run.

The split groups identical ordered major opcode sequences, distinguishing SPECIAL operations. Prior identities and shapes from the 879 historical extents and the previous C manifest are excluded from fresh and development, as are known SDK signatures. Of the remaining bounded families, the low 32 bits of the shape digest modulo three select validation on remainder one. The first pass used 311 development, 160 fresh, 908 prior and 793 exploratory entries. Different shapes can still be related. Fresh means unseen by these prior recorded experiments, without guaranteeing no human has viewed a routine. Later runs are regressions only.

### First pass

[Per-entry measurements](../../../experiments/task5_first.tsv) are frozen before the new shared context and qualified-read rule. Empty scores mean no linked output for that measure. This is an observation log. Replaying the current driver includes newer discoveries.

| Bytes | All linked / queued | Raw exact | Best exact / queued | Rate | Fresh linked / queued | Fresh raw → best |
|---|---:|---:|---:|---:|---:|---:|
| 1–64 | 534 / 555 | 310 | 385 / 555 | 69.4% | 6 / 6 | 2 → 5 |
| 65–128 | 337 / 360 | 35 | 152 / 360 | 42.2% | 12 / 12 | 1 → 5 |
| 129–256 | 382 / 438 | 3 | 123 / 438 | 28.1% | 18 / 20 | 0 → 4 |
| 257–512 | 333 / 407 | 0 | 46 / 407 | 11.3% | 22 / 24 | 0 → 2 |
| 513–1,024 | 159 / 242 | 0 | 3 / 242 | 1.2% | 29 / 58 | 0 → 0 |
| Over 1,024 | 53 / 170 | 0 | 0 / 170 | 0% | 11 / 40 | 0 → 0 |
| Total | 1,798 / 2,172 | 348 | 709 / 2,172 | 32.6% | 98 / 160 | 3 → 16 |

The 709 drafts span 64,884 bytes. Only 169/1,200 bounded extents matched. Weak leads supplied 540 hits. The fresh result was **16/160 (10%), 2,188/132,956 bytes**. Of 98 fresh functions over 512 bytes, 40 linked and none matched. All three large first-pass wins were exploratory. The first six-worker development pass took 82.62 seconds and 2,019 trials. Completing the sweep with those cached took 282.81 seconds and 9,299 more trials. A subsequent seven-worker pass with shared definitions and additional fields gained four typed matches and lost none, taking 325.32 seconds and about 1,934 CPU seconds. A warm replay took 2.29 seconds. Those four were 800098BC, 800099B0, 800405CC and 8005BE14. The last remains a weak lead.

The historical replay retained SHA-256 `ba4d69272c4ad19e3b4256cff6cdee20905878b9535f6575f93ecda3ac569e7c` for the 879-entry baseline and `1ee1ba31ab4c89234dd3c06939bfc4678c4f2cf8dd60be126dd71a2749ebcca8` for Task 4 all.tsv. Its outstanding exact review queue is now empty. The first Task 5 score log has digest `9501d57aba047499e7fa7793c1083db5f3836d5185ded36d4f3d4165df6b4c5e`.

### Current replay and cache costs

With six workers, a clean sweep before the final release signature took 546.89 seconds (about 2,005 combined user and system CPU seconds under concurrent workloads). It made 11,326 compiler trials. The shared +684 field and the qualified-read experiment helped recover 80057D64 and 80079510. After adding the verified texture_release signature, the driver reused 2,091 results and ran 628 trials on the other 81 candidates in 29.27 seconds. It gained and lost no exact hits in that step. A second run reused all 2,172 results in 2.18 seconds. The final summary records 11,327 trials across cached and refreshed entries.

The frozen plan with current context gives 1,800 linked, **716 exact and 67,060 draft bytes**. By increasing size bucket the exact counts are 386, 152, 127, 47, 4 and 0. The fresh rows still have the same 16 hits. Removing maintained extents with the live plan leaves 1,708 linked out of 2,080 and 629 exact drafts spanning 51,188 bytes. Of those, **90 are bounded**, 346 are address-derived and 193 follow a return. The other 1,451 candidates divide into 1,079 linked divergences and 372 without linked output. These are review and reconstruction workloads, with zero automatic admissions. The live search reused all results in 2.15 seconds after census generation.

* build/scale/all.tsv SHA-256 `80df2406b8c628b9e2249442e6742c283016a417c31a33e1e4b50d6818217b6f`
* build/scale/live-all.tsv SHA-256 `07a6151ac80b2192d2460114d767e93ed4ae88439e54522ee44302107c65e33f`

## Maintained source coverage

These are [disjoint working groups](../../../tools/coverage_map.py) by source unit, with stage ownership first. Their denominators count attempted implementations. Authorship and precise subsystem boundaries remain open. In particular, decision routines include enemy-facing tests and action selection, without identifying every enemy. Actor/process includes eight fixed-point and pixel bounds helpers at 8003147C–80031564. The distance and floor comparisons in 800099B0 add coverage of physics consumers. A complete collision solver is still outside the reviewed set.

| Group | Exact / attempted | Bytes exact / attempted |
|---|---:|---:|
| Actors and processes | 68 / 71 | 7,148 / 7,900 |
| Animation and actions | 82 / 82 | 7,076 / 7,076 |
| Audio | 29 / 30 | 1,620 / 1,752 |
| Decisions | 33 / 33 | 6,316 / 6,316 |
| Graphics and resources | 33 / 34 | 5,784 / 6,088 |
| Library candidates | 9 / 9 | 344 / 344 |
| Math | 10 / 10 | 740 / 740 |
| Movement and combat | 40 / 40 | 4,888 / 4,888 |
| Pickups and inventory | 22 / 22 | 4,912 / 4,912 |
| SDK | 1 / 1 | 36 / 36 |
| State, panels and input | 22 / 22 | 3,512 / 3,512 |
| Utilities and platform | 24 / 25 | 1,228 / 1,400 |
| Bridge | 3 / 3 | 420 / 420 |
| Earth | 3 / 3 | 284 / 284 |
| Fire | 5 / 5 | 784 / 784 |
| Fortress | 1 / 1 | 124 / 124 |
| Prison | 1 / 1 | 68 / 68 |
| Temple | 3 / 3 | 740 / 740 |
| Water | 2 / 2 | 196 / 196 |
| Wind | 6 / 6 | 676 / 676 |

The pickup panel crosses these groups. It is a separate view of the same bytes.

## SDK evidence

The [independent fixup check](../../../tools/sdk_exact.py) starts with the pinned local ultralib probes at GCC 2.7.2 O3. Each unmodified function needs a unique signature in both directions in its version. For external references, infer symbol bases from other units only, requiring agreement. Local .text relocations use the unit base and addend. Replay R_MIPS_26 and paired HI16/LO16 with signed-low carry. Reject missing, ambiguous and unsupported pairs. A queue sentinel is accepted only when the separately located run and active queue pointers agree and the target is the null, priority −1 pair expected in thread.c. Compare the full bytes including all operands. These are cross-checks within one ROM, with no unique release attribution.

H and I each give 46 full matches covering 12,660 bytes, 21 unresolved and one conflicting among 68 unique masked probes. J, K and L each give 22 full matches covering 2,472 bytes. Do not add across profiles. The maintained osCreateMesgQueue reconstruction at 8008ECA0 also matches the SDK trial.

The I conflict is the local call at osPfsIsPlug +94 hex. The compiler placed the second helper at 80095020. The game calls 80095040. The first helper has a 16-word zeroing loop. Adding that clear before assigning the status word and delaying pointer initialization until afterwards in the ignored preprocessed file reproduces the 196-byte first helper and shifts the second by 32 bytes. The anchored unit then matches in full at 80094E00, 80094F7C and 80095040, spanning **756 bytes**. The final helper has two masked locations on its own. Its offset in this unit resolves the ambiguity. The [verification list](../../../config/sdk_verified.tsv) distinguishes the three modified-source results from 46 unmodified I matches. These 49 trials are evidence only. No third-party code or object is installed in the mixed build by this tool.

## Census and remaining effort

There are **472 confirmed roots and 2,023 provisional candidates**, down from 2,114 provisional. The new SDK C entry already had a signature. The 468 reviewed extents cover 65,980 bytes plus four separate system roots in the root count. The unchanged signature census keeps the additional two PFS helper associations in the separate SDK ledger pending source review. Of the provisional entries 1,054 have direct/documentary evidence, 604 are address-derived and 365 follow a return. The current plan can try 2,080 extents, including 1,114 bounded. Review the shared, fragmented, system and open cases separately.

* Both Fortress clone sites pass type 15 hex. 802EF29C targets 802EFDA8 and 802EF2AC targets 802EF304. The two Ghidra labels at +8 identify the frame setup inside each process. The preceding pair materializes a load into v1. Keep both full entries and the external labels for reference. No external metadata changed.
* Two calls, three exception-handler jumps and one tail candidate enter 80096594. The 380 bytes through 80096710 exclusive terminate in eret. Keep one shared interval, without assigning exclusive ownership to one caller. The three slot-copy candidates and detached regions remain unresolved.
* Of 140 jalr sites, 800393CC has 19 distinct stock record targets. This does not bound possible runtime state. 32 sites have an adjacent load to the jump register. The displacement is a lead only. See build/indirect.tsv.
* Scanning all aligned raw returns outside the mapped CPU windows gives six in IPL3 and eleven in RSP windows. All five balanced-frame leads are in IPL3. This search misses compressed code, tail-only entries and other return conventions. No stage text end was moved.

The disjoint build/ledger.tsv assigns 44,896 bytes to likely game C, 1,620 to audio C, 344 to other library candidates, 12,660 to verified SDK, 756 to the SDK variant, 5,736 to remaining masked signatures, 60 to startup assembly and 344 to context assembly. It counts the 36-byte maintained queue routine under SDK only. The balance of mapped bytes retains its flow or padding classification. Outside the CPU windows it accounts separately for 4,032 IPL3 bytes, 8,888 RSP window bytes, 4,193,424 data-window bytes, 10,672,316 unresolved package bytes, 1,086,624 fill bytes and the 24-byte post-RSP gap. Data labels express the current map and can contain unidentified material.

Six maintained nonmatches occupy 1,360 original bytes. The remaining word edit distances are 21 for deque_init, 30 for actor_list_insert, 63 for controller_clone_alloc, 63 for func_80035260, 22 for text_width and four for wess_tick_service. The [clone experiment](../../../experiments/clone.c) reduces 63 to three by constraining pointer allocation and changing load and update order. GCC still takes a different null branch and drops a jump and its delay slot. Keep the maintained implementation and assembly fallback while the aliasing and failure path are unresolved. Large routines need manual type and control-flow recovery before the compiler can score many of them. Review time cannot be projected reliably from compile time.

No game emulator or gameplay automation was used. The [manual validation protocol](../../research/runtime.md) still applies to scheduler timing, pickup persistence and the PS1 Bridge refresh question.
