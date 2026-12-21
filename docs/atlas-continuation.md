# Atlas I continuation

Branch `atlas/architecture`, base `3483f6a`. Work from the latest published
head. This draft is incomplete. Leave merging to the owner after Mark's review.

1. **Intake and placement guard complete.** No recoverable 20d8b84 or existing
   Atlas PR. The flat tree has 1,288 units, 110 headers and six units spanning
   scopes. `python3 tools/source_tree.py`, its bank ownership regression,
   the dashboard and semantic checks pass. There are 2,253 exact entries
   covering 721,472 of 811,908 bytes. Private verification is in progress.
2. Next, move N64 sources by resident subsystem and individual stage bank.
   Keep the six multi-scope units explicit. Route tools through the unit
   index. Preserve the basenames used by compiler profiles.
3. Trial compatible consolidations, retaining only exact groups. Compare
   scoped manifests, historical reports and parsed definitions.
4. Organize research, tests and supporting tools. Update navigation, evidence,
   tracker, project guidance and handoff. Run final verification and publish
   the campaign report before marking this PR ready.

Resume with a separate clean worktree at the base. Run `make n64-check`
there with private ROM and pinned ULTRA as in [targets](targets.md). Keep
build/functions-O2.json outside both builds for PREVIOUS. No private input
or generated ROM belongs in Git. Recheck main and open PRs on resumption.
