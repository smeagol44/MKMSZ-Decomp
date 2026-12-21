# Task 8A · Automated recovery and integration

## Target ownership

Base is merged PR #9 (4ef42ec). This branch owns the remaining **exact draft** cohorts from Task 7's live sweep, identified by scope and entry.

* 43 GCC rewrite failures, 59 IDO drafts and 86 weak or open-review rewrites. Byte equality alone cannot establish an extent.
* Shared promotion, declaration and profile tooling. For the frozen Task 6 unlinked large cases, only general stack and switch recovery experiments, without claiming gameplay functions.

Excluded are Opus's large gameplay reconstructions and all four maintained nonmatches, plus Duet's independent small and medium near-matches. No new near-match search or manual large-function work is reserved here. Preserve the historical queues, benchmarks and all 887 existing digests.

## Measured result

**989 of 993 maintained functions match.** The mixed build contains 132,408 matching bytes out of 811,908 mapped CPU bytes (16.31%), up 8,108 bytes from 124,300 (15.31%). The first 887 digest lines are unchanged. All four nonmatches retain assembly fallback. No new fixed registers were introduced. Total game function count remains unknown.

The ownership section above records the initial assignment. Replaying merged PR #9 gives **187** outstanding exact drafts (9,288 bytes). Task 7 reports 350 drafts and 163 additions, which also yields 187. Its breakdown of 248 successful GCC rewrites less 163 additions would yield 85 holds, but the same report lists 86. The merged tree reproduces all 86 holds, 36 placeholder failures, three build failures and **three** differing rewrites. I found no fourth differing entry in that tree. The old filter also skipped two GCC profiles with trailing options along with 57 actual IDO drafts. The original reports and benchmarks remain unchanged.

| Replayed group | Drafts | Exact rewrites | Integrated | Integrated bytes |
|---|---:|---:|---:|---:|
| GCC placeholders | 36 | 36 | 33 | 4,764 |
| GCC build failures | 3 | 3 | 3 | 676 |
| GCC differences | 3 | 3 | 3 | 204 |
| GCC with an extra option | 2 | 2 | 2 | 704 |
| IDO | 57 | 57 | 51 | 1,592 |
| Previously weak or open | 86 | 86 | 10 | 168 |
| **Total** | **187** | **187** | **102** | **8,108** |

The [scoped ledger](../../../experiments/task8a_review.tsv) records the earlier result, profile, repair mode, evidence, admission and supporting ROM offsets or store PCs. The 85 remaining holds total 1,180 bytes. Of these, 83 lack independent support under this review, 80061FA8 is an open jump and the previously documented 8008FB70 SDK stub still lacks a reliable call contract. The largest addition is 484 bytes. No independent small or medium near-match search was run.

## Boundary checks

The [promotion pass](../../../tools/promote.py) applies the Task 6 interior-transfer veto before extending the [boundary ladder](../../../tools/extent.py). Independent anchors are bank-specific. The final census moved 8,108 bytes from weak flow into confirmed root flow. The 805,904-byte flow union and all edge totals are unchanged.

| Evidence | Functions | Bytes |
|---|---:|---:|
| Balanced frame and saved return | 57 | 6,740 |
| Pointer and terminal return | 6 | 400 |
| Flanked return | 1 | 20 |
| Referenced short return and independently known successor | 29 | 232 |
| Closed predecessor and known successor | 8 | 632 |
| Repeated callback stores | 1 | 84 |

* Eight of the old weak stubs have data references and an independently marked successor. For example, ROM offset A1034 points to 8003C7E8, followed by the separately referenced 8003C7F0. The IDO bank of callbacks includes 21 short returns with argument spills. Census switch slots are removed from the data pointer evidence. Unreferenced runs of identical returns stay on hold.
* The 20-byte 8004CF28 lies between the end of the maintained 8004CEA4 and the directly called 8004CF3C. Closed gaps require a contiguous unshared predecessor with no unresolved edges or a maintained extent, a preceding return and delay slot, and a single terminal return in more than two words.
* The maintained [debris processes](../../../src/n64/resident/unclassified/8005/debris_processes.c) store 8005DEF4 at controller offset 0x70C at 8005E11C, 8005E6F8 and 8005E9F4. The detector accepts an adjacent store or a call delay slot. The return ends at the maintained 8005DF48.
* Earth and Fortress each have a different 802ECE30 implementation. The bank prefix keeps their C symbols distinct. The stage 4 call at 8003B028 retains its 802F02C0 VMA.

## Rewriting and source review

[Typed repair](../../../tools/rewrite.py) recovers indexed tables from scaled indices, signed displacements and matching access widths. It keeps unresolved expressions out of admission. Address-taken scalar locals retain the width inferred at the call. Signed difference trials preserve unsigned subtraction and cast the result for a signed comparison. The two guided units retain GCC 2.7.2 O2 with `-fno-cse-skip-blocks`. IDO 5.3 uses its own target, flags and object linker. Contiguous callbacks share a translation unit only when the final linked symbol sizes and positions agree.

The generated drafts are intermediate results. Reviewed source shares [triple views](../../../src/n64/include/triples.h), [action views](../../../src/n64/include/action_view.h) and [audio reads](../../../src/n64/include/audio_read.h). Field names describe observed access patterns. Original types, array bounds and symbol names remain unknown. The O2 build rechecks the edited and grouped source independently of draft success.

Some declarations are deliberately local register views. 80030F68 zero-extends both inputs, and 80052E40 sets three outgoing words although 80054650 uses only the first. Calls at 80004784 and 80031A88 consume v0 from callees previously seen only with ignored results. The sequence helper's result is forwarded by 80081860. For 80058F9C, stock actor_clear_motion and 8002B1EC preserve a0. The next call uses a linker alias to avoid an extra argument reload. This last dependency is specific to the stock linked implementation and cannot be assumed for an arbitrary C compiler or a different callee.

## Previously unlinked large functions

[Diagnostic replay](../../../tools/unlinked.py) takes exactly the 144 unlinked identities and sizes from the [Task 6 snapshot](../../../experiments/task6_large.tsv). [Results](../../../experiments/task8a_unlinked.tsv) show **28 newly linkable trials** covering 40,788 input bytes, ten text-only and 18 with compiler-local read-only data. Eight agree on detected frame size. No trial was exact. 107 still fail compilation or linking and nine have unsupported output.

* The frame pass recovered 86 missing slot names across 16 drafts. It uses one aligned byte-addressed frame for overlapping accesses, including a halfword at 0x1E inside the word at 0x1C. Access widths must agree with direct stack operands. It rejects missing widths, ambiguous signed loads and out-of-frame accesses. Eleven of the 16 linked. An unresolved saved register is never initialized to a guessed value.
* Of 27 extents containing census dispatches, 26 were annotated by the earlier pass. The new pass finds switch syntax in all 27, and 17 link. At 80048D90 the indexed load uses a saved base initialized well before the dispatch. The diagnostic input exposes the same address to m2c at the load. At 80028F3C the parser failed on a previously scaled selector. The repair requires a complete case index set for the matching census table. Both link, with 59 and 671 word edits respectively.
* Diagnostic C can still contain invalid type hypotheses. A parsed switch does not prove all control flow. Compiler-local tables keep their own placement in the trial ELF. None of those data or code bytes is substituted in any ROM build.

## Reproduction

Use the [build setup](../../../README.md) and [pinned m2c and ultralib revisions](../../research/sources.md). The replay requires the PR #9 merge commit in local Git history. It exports that revision into a temporary directory, regenerates the original census and assembly for the frozen identities, runs the old promoter, then loads the new header views and promoter. It compares the resulting ledger byte for byte. To rediscover the candidate list separately, run `make scale-live` in a clean 4ef42ec worktree with its original sources. Running a live sweep after promotion excludes the new maintained functions.

```sh
make replay8a ROM="$ROM" M2C=../m2c JOBS=4
make unlinked ROM="$ROM" M2C=../m2c JOBS=4
cmp build/unlinked.tsv experiments/task8a_unlinked.tsv
make verify verify-sdk test ROM="$ROM" ULTRA=../ultralib
python3 tools/units.py
python3 tools/progress.py --census
python3 tools/progress_dashboard.py --check
```

All three 16 MiB builds compared byte-for-byte with the clean input and returned SHA-256 `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`. The external SDK build uses 14,256 external bytes and replaces the local 36-byte queue. All 72 regression tests passed. The grouped GCC check verified 136 contiguous groups. No emulation or gameplay testing was performed.
