# Atlas I continuation

Branch `atlas/architecture`, base `3483f6a`. Work from the latest published
head. This draft is incomplete. Leave merging to the owner after Mark's review.

1. **Intake and placement guard complete.** No recoverable 20d8b84 or existing
   Atlas PR. The flat tree has 1,288 units, 110 headers and six units spanning
   scopes. `python3 tools/source_tree.py`, its bank ownership regression,
   the dashboard and semantic checks pass. There are 2,253 exact entries
   covering 721,472 of 811,908 bytes. Private verification is in progress.
2. **Placement complete.** All 1,398 N64 source/header blobs moved intact.
   The index resolves compiler keys under src/n64. Build, audit, promotion,
   evidence paths and tracker follow it. Placement, semantics, dashboard
   and tracker validation pass. Full tests and private comparisons pending.
3. **Grouping checkpoint.** 28 adjacent groups, 78 functions, 1,238
   remaining units. Individual GCC trials linked to their original hashes.
   See config/unit-migrations.tsv for every scoped transition. Preflight
   against the base mixed report, dashboard, tracker and 22 focused tests
   pass. Final mixed and SDK comparisons, tests and parsed diff still
   require the closing verification record.
4. **Research and tests grouped.** Use tools/run_trace.py and tests by
   domain. All 111 probe modules import. 374 tests discovered. 23 focused
   checks, partner reload and both projection panels passed. Full parsed
   comparison with 3483f6a now passed with zero changes.
5. **Archive and references migrated.** See [documentation index](README.md).
   2,745 local Markdown destinations pass. Tracker generation validates
   nested reports. The first complete suite on the placement checkpoint
   exposed a stale host deque include. Its targeted test passes here.
6. **Review follow-up.** At `99764ac` both host diagnostics completed
   against `3483f6a`. The source comparison found no new signature or
   storage conflicts. Commit `0eda824` fixes stale same-process reads
   after promotion. The three-package self-test passes. The original
   CI suite failed on batch provenance and disassembly import order.
   This checkpoint fixes both and updates the census test identifier.
   Focused checks pass. Confirm the full suite and CI on the new head.
7. **Package and guidance checkpoint.** The two failures were corrected
   in `92174d3`. [All 377 tests](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/50912218296)
   and the tracker workflow passed. The [ownership guide](architecture.md),
   agent instructions and roadmap describe placement, historical replay
   and domain tests. One stale test reference inside the player dispatch
   comment was corrected with identical preprocessed output.
8. **Inventory passed.** Reproduce from an Atlas checkout with
   `python3 experiments/atlas/inventory.py /path/to/clean-main`. Both
   worktrees need setup and separate scratch builds. The host and layout
   inputs reconcile across 78 rows, with all 110 headers, 168 type layouts
   and 2,236 package declarations preserved. Scope and compiler assignments
   are unchanged. See the 71 reporting-category moves in the output.
9. **Remaining.** Assembly and mixed comparisons on both sides pass.
   Record external SDK results, tracker receipts, both handoffs and
   the campaign report. Keep the branch in draft until checks pass.

Resume with a separate clean worktree at the base. Run `make n64-check`
there with private ROM and pinned ULTRA as in [targets](targets.md).
Keep `build/functions-O2.json` outside both builds for `PREVIOUS`.
No private input or generated ROM belongs in Git. Recheck main and open PRs.
