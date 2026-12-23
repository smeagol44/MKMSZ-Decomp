# Task 6 · Source integration and large functions

## Result

Starting at [merged Task 5](https://github.com/smeagol44/MKMSZ-Decomp/commit/0c08030b96e7f720f6ee022f07b788bf46fb010c), the mixed build gained **295 exact functions and 24,232 bytes**. The first 397 scope/name/digest records are unchanged. Tests pin their ordered SHA-256. All 19 record callbacks and all 25 entries in the pickup panel still match. No gameplay or emulator automation was used.

| New exact C | Functions | Bytes |
|---|---:|---:|
| Frozen backlog | 280 | 18,484 |
| Previously nonmatching engine C | 4 | 1,096 |
| Newly recovered functions over 512 bytes | 4 | 3,484 |
| Three dictionary helpers, 8003FC04, 8003FD30, 80032FBC and 8002FCDC | 7 | 1,168 |
| Total | 295 | 24,232 |

The [manifest](../../../config/functions.tsv) contains **692 matches and 2 nonmatches**. Matching C accounts for 71,128 / 811,908 mapped CPU bytes (8.7606%). Of these, 71,100 fall inside 805,904 bytes of provisional static flow (8.8224%). Neither count supplies an all-game function denominator. The 99 source units include noncontiguous groups. Linking 90 contiguous GCC groups verified 324 functions together, with ELF symbol values, lengths and body hashes. The O1/O2/O3 matrix yielded 297/692/642 exact bodies out of 694 at each level. Admission uses the specified O2 profiles.

### Disjoint accounting

Each build writes a production ledger alongside its JSON report. Each column sums to 16,777,216 bytes. A nonmatching body ships once through the assembly fallback. The assembly-only build also assembles the matched areas locally.

| Producer | Mixed | With external SDK |
|---|---:|---:|
| Maintained matching C without fixed registers, excluding SDK | 70,008 | 70,008 |
| Fixed-register matching C | 1,084 | 1,084 |
| Local SDK queue implementation | 36 | 0 |
| Verified external SDK | 0 | 14,256 |
| Maintained assembly with startup alignment | 424 | 424 |
| Nonmatching C in generated assembly | 264 | 264 |
| Other generated assembly | 740,092 | 725,872 |
| Reconstructed data | 2,236 | 2,236 |
| Generated fill | 1,086,624 | 1,086,624 |
| Binary passthrough | 14,876,424 | 14,876,424 |
| Unassigned post-RSP gap | 24 | 24 |

Ownership is a separate question. The mixed build contains 637 likely game functions (68,728 bytes), 45 audio functions (2,020), nine other library candidates (344) and one SDK implementation (36). The game class is a location-based estimate. Attribution remains provisional near library boundaries. The 689 local matches without explicit register bindings include the SDK queue. Per-unit optimization options remain in [native.py](../../../tools/native.py). The optional SDK build supplies 85,348 unique CPU bytes from C (10.5120%), counting the queue once.

## Reviewing the outgoing Task 5 sweep

The [frozen input](../../../experiments/task6_baseline.tsv) reproduces the final 2,080-candidate sweep. Its SHA-256 is 07a6151ac80b2192d2460114d767e93ed4ae88439e54522ee44302107c65e33f. Its 629 exact outputs were all screened. The [review ledger](../../../experiments/task6_review.tsv) records scope, address, length, evidence, source unit or a dash for deferred work, identical-body count and initial pointer locations in ROM.

| Original evidence | Screened | Integrated | Integrated bytes | Deferred | Deferred bytes |
|---|---:|---:|---:|---:|---:|
| Bounded | 90 | 88 | 6,496 | 2 | 16 |
| Address-derived | 346 | 151 | 9,692 | 195 | 25,740 |
| Post-return | 193 | 41 | 2,296 | 152 | 6,948 |
| Total | 629 | 280 | 18,484 | 349 | 32,704 |

This is 44.5% by count and 36.1% by bytes in one review cycle. The remaining entries have automated review evidence only. There is no defensible manual functions-per-hour estimate. The two bounded holds are bare returns. The caller at 80003138 currently forwards a result from 80017F68, but the stub leaves the result register untouched. The library-area entry 8008FB70 has many callers and no distinctive implementation for attribution. Giving either an arbitrary prototype would hide the uncertainty.

[Review tooling](../../../tools/review.py) checks the saved compiler files and compares each linked draft to its scoped input. It reports loads, stores, argument-register masks and offsets, direct callees, shared field names and arity, pointer or narrow-type warnings. Register uses can occur after reassignment. They are leads for reading the caller. The scan flagged 68 drafts for signature review and 227 with raw field expressions. Of 149 entries sharing a digest with another draft, 53 were integrated. Separate callbacks with identical bodies keep separate identities. For example, three groups of status callbacks share three bit operations. The source keeps their nine addresses.

The review rejects direct transfers into a candidate interior. The 192 weaker promotions have additional evidence beyond their queue tier. Of these, 178 have a balanced private frame, matching return-address save and reload, and one terminal return. Ten have a resident or bank-local data reference and a complete return. Four are bounded by separately established neighbors with complete returns. These checks support manual review and never update the manifest. The 8002ECC0 pair writes actor and controller links in both directions. Its neighbors bound the 52-byte body. The 8005BE14 body has its own frame and 140-byte extent. The shared controller view now follows the actor link at +63C and partner controller at +640. Other offsets remain numeric where their meaning is uncertain.

A separate clean live run searched 1,785 candidates in 10,131 trials (274.39 seconds on this host), linked 1,418 and found **351 exact drafts, 32,916 bytes**. All 349 deferred results reproduced. Two additional post-return candidates appeared at global 8004D0F0 and Temple 802EDF2C. They remain outside the build. The live backlog contains 2 bounded, 195 address-derived and 154 post-return drafts.

## Large-function results

[Diagnostic trials](../../../tools/large.py) replay the [407 historical cases](../../../experiments/task6_large.tsv). They made 382 additional compiler attempts. Sources generated under build/ are disposable and can contain incompatible guesses. Only independently rewritten, compiled and relocated source enters src/.

| Cohort | Cases | Linked before | Linked after | Automated exact | Integrated |
|---|---:|---:|---:|---:|---:|
| 513–1,024 bytes | 237 | 156 | 179 | 3 | 3 |
| Above 1,024 bytes | 170 | 53 | 84 | 0 | 1 |
| Total | 407 | 209 | 263 | 3 | 4 |
| Task 5 fresh subset, already included | 98 | 40 | 50 | 1 | 1 |

The 98 were fresh in Task 5. These results are a historical replay. One of the recovered actor functions is in that split and shares a repair with its sibling. No independent new blind family was established. Running the same repairs on the **remaining** 403 large candidates after integration raised linked coverage from 205 to 259 and produced zero further exact matches.

### What changed

* **Types and call context.** m2c can turn the fourth argument into the third when the third is unused. In the documented 8002FCDC / PS1 80041BF0 pair, both sides save a3 as the base, follow word offsets through records tagged 8, then fetch a fifth argument at frame+16. Both update the same five actor offsets in order. The final controller halfword is +6BE on N64 and +3BE on PS1. [The static checker](../../../tools/actor_pair.py) verifies these landmarks in 324 and 340 bytes respectively. The N64 source uses the observed five slots and a 16-bit flags accumulator. No PS1 structure was imported.
* **Unlinked functions.** A pass that suppresses speculative stack-spill recovery produced 29 newly linkable bodies. A second pass with actor fields and switches disabled added 25. Both can relax inferred extern prototypes while retaining actual call arguments. These are diagnostic type hypotheses. A successfully linked trial can still be unusable. Of 263 linked bodies, 131 disagree on detected frame size, 125 have the same detected frame and seven lack a detected frame on both sides. The 144 unlinked cases still need stack, control-flow or data recovery.
* **Control flow.** The switch helper annotates matching indexed loads and preserves repeated local case labels. It annotated 26 inputs. In 25 an attempted output contained a switch without the specific unparsed-table warning. That is a syntax indicator only. No jump table was promoted on that basis.
* **Machine-code feedback.** The pass limits refinement to near matches and uses the number of differing block pairs to narrow store trials. Three adjacent writes to distinct members can move an indexed load ahead of other stores. This is a speculative aliasing change that needs source inspection. In [8002F00C and 8002F264](../../../src/n64/resident/actors/actor_spawn.c), reading the actor-indexed field early reduced 12 and 11 edits to zero in blocks 8002F0BC and 8002F2F4. Both frames stayed at 48 bytes. The [paired GCC dumps](../../../experiments/task6_rtl.tsv) show unchanged global pseudo counts (1 and 9), allocations and schedule totals. Aggregate register pressure alone would miss these differences.
* **Widening.** [80056D50](../../../src/n64/resident/combat/defeat_reactions.c) uses a wide unsigned temporary for subtraction-based range checks alongside low-half equality tests. The load remains a halfword. Initial RTL zero extensions dropped from 12 to 10, then both versions had nine after combine. The final schedule sum dropped from 204 to 203. Two word differences disappeared at the blocks starting 80056FDC and 80056FF4.
* **Above 1 KiB.** [Temple 802EE1BC](../../../src/n64/overlays/temple/temple_action.c) is installed as a player action at 802EE074–802EE080. The stream test reads a whole word. Correcting it reduced 13 edits to 11. Manual changes to the trigger load and the lifetime of the side value before updating the action and reloading the player removed the rest. The complete 1,172 bytes match without bindings. The general pass still cannot solve that final ordering.

### Engine follow-up

| Function | Outcome |
|---|---|
| controller_clone_alloc | 252 exact bytes. Test the free-list head separately, execute the successful path first, preserve the observed word-zero load and bind the child to v0. The compiler emits one head read. The scalar declaration costs 15 edits, removing the binding costs 56. |
| deque_init | 172 exact bytes. Derive the cursor inside the nonempty case after the mask calls. Give the count minus one its own lifetime. No binding. |
| func_80035260 | 368 exact bytes. The matrix base and translation at +14 hex share an address calculation. Apply x, y, z offsets in order and add both margins before comparing. No binding. |
| text_width | 304 exact bytes. The character binding to a3 prevents an exchange with the accumulator. Removing it costs 22 edits. |
| actor_list_insert | 132 original bytes in assembly. The maintained version differs by 30 word edits. Attempts with separate layer reads and loop guards did not explain the 32-byte frame. |
| wess_tick_service | 132 original bytes in assembly. Four differences all concern the fraction sum in v0 versus t9. Reordering updates, changing local types and varying the return path did not resolve allocation. |

Only mask 15 of the 16 Amulet binding combinations matches. The fully unbound body still has 13 word edits, 10 global pseudos instead of eight and the same frame and schedule sum. Additional unbound declaration and ordering trials did not improve this to zero. The 528-byte constrained version stays in place. The [RTL tool](../../../tools/rtl.py) reproduces the binding ablations.

## SDK ownership and external build

Use the [pinned ultralib checkout](../../research/sources.md) as an external dependency. No vendor source or object is included. The [external profile](../../../tools/external_sdk.py) compiles 159 os/io units under I. It verifies 58 unmodified functions (13,500 bytes), leaves 22 unresolved and sees one conflicting unmodified function. Replaying the existing PIF clear change on a local preprocessed copy of io/pfsisplug verifies three adjacent functions (756 bytes) including the conflicting entry. All 61 accepted ranges across 46 units are in [the independent manifest](../../../config/sdk_external.tsv). The combined attribution ledger includes another 5,600 masked-only bytes. These remain in assembly.

This adds 12 functions and 840 bytes to Task 5's source evidence. They include both controller CRC routines, the three device-busy probes, osSpTaskStartGo and osSetEventMesg. Wider cross-unit references help resolve relocations. A function cannot supply its own independent relocation evidence. The profile checks each accepted range and digest before inclusion. External and local osCreateMesgQueue bytes at 8008ECA0 must agree exactly, and the external build replaces that range only once. The [earlier H/I versus J/K/L comparison](task5.md) remains relevant. I reconstructs these bytes, but the matching subset cannot prove the shipped library version. Unpaired local references, exception and timer symbols, and unresolved object tails remain open.

## Boundaries, indirect calls and data

The [census](../../../config/census.json) has 779 confirmed roots and 1,716 provisional ones (941 direct or documented, 452 address-derived, 323 post-return). The 307 additional confirmations reflect 295 more local matches and 12 additional SDK extents. Reviewed ranges now cover 91,292 bytes including context assembly and SDK signatures. This figure includes masked evidence. The flow denominator, 380 shared bytes and 28 matched bytes outside flow are unchanged. The static graph still contains 140 jalr sites.

* The matched dispatch at 80032FBC uses a zero-extended selector, waits forever on an empty slot and calls through the table at 8009FB08. The largest observed constant selector is 24. [The initial 25 slots](../../../tools/selector_data.py) encode nine nonzero targets for 80032FF8. A zero slot in ROM does not establish that a call hangs at runtime. The table is writable and its full length is unknown.
* The matched setter at 80083B70 receives 800012CC at the call at 80001328. The matched reader calls through 800BA590 at 80083B90. This is one possible installed target. Other writers could change it. Together with the 19 pickup callbacks, the indirect report has target evidence at three sites.
* The mixed and external builds reconstruct the 2,064-byte file table, 100 bytes of action slots and [72 bytes of graphics metadata](../../../tools/rsp_data.py). The task prefix uses virtual addresses from the map. The five descriptors use text-relative byte offsets, inclusive transfer lengths and IMEM destinations. Their final extent ends at ROM 9B128. Keep 24 following bytes unassigned and the seven RSP text windows (8,888 bytes) in passthrough. The audio transfer overlaps the graphics data window. The descriptors do not resolve exclusive data ownership.
* The three [dictionary helpers](../../../src/n64/resident/resources/dictionary.c) match. The [independent host decoder](../../../tools/packages.py) reads flag-1 packages as MSB-first LZW after a big-endian size word. Codes 256 and 257 reset and end the stream. Width grows from 9 to 12 with the early-change rule. All 58 streams end at their declared decoded length. Their 3,432,480 stored bytes produce 6,137,036 bytes in memory. There were 668 clears, 21,879 next-code special cases and 453 trailing stored bytes across packages. No raw big-endian jr ra sequence appeared. Length agreement alone cannot prove content identity or exclude embedded code. No decoded assets are written. The main 8007C620 decoder still needs C recovery.

## Reproduction

Follow the [base setup](../../../README.md) and [pinned dependencies](../../research/sources.md). Set ROM and PS1 to absolute paths outside the checkouts. Run from this revision with m2c, ultralib and the Ghidra metadata available as siblings. A second worktree preserves the previous queue and the original draft context. A clean baseline must use Task 5's headers, manifest and symbols.

```sh
export ROM=/absolute/path/to/MKMSZ.z64
export PS1=/absolute/path/to/unpacked-ps1.zip
export GHIDRA=/absolute/path/to/MKMSZ-Ghidra
git worktree add --detach ../task5 0c08030b96e7f720f6ee022f07b788bf46fb010c
make -C ../task5 setup
make -C ../task5 scale-live M2C=../m2c JOBS=6
cmp ../task5/build/scale/live-all.tsv experiments/task6_baseline.tsv
make review-drafts BASELINE=../task5/build/scale
cmp build/review_decisions.tsv experiments/task6_review.tsv
make large M2C=../m2c BASELINE=../task5/build/scale JOBS=6
cmp build/large.tsv experiments/task6_large.tsv
cmp build/large_rtl.tsv experiments/task6_rtl.tsv
make large-live M2C=../m2c JOBS=6
make test matrix verify
make verify-sdk ULTRA=../ultralib
make coverage rtl packages actor-pair
python3 tools/progress.py --census
python3 tools/units.py
python3 tools/divergence.py "$ROM"
```

The frozen large-function and paired RTL reports reproduced byte for byte on a second run. Generated diagnostic drafts can trigger compiler warnings. Each maintained function must independently pass the linked byte and length checks. The assembly, mixed and external outputs all compare byte-identically to the supplied ROM, SHA-256 9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6. All 60 regression tests passed. No runtime behavior was inferred from a test session.
