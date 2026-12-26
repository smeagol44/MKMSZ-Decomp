# Atlas VII — Verify the change, not the project again

This is the default development and review policy. It supersedes blanket
local rebuild and repeat-verification checklists, not correctness, evidence
or release requirements.

## One pass through the work

1. Start from a known merged SHA. Read only the relevant instructions,
   changed surfaces and current ownership. Trust its verified baseline; do
   not reproduce intake or old investigations merely because a new task began.
2. Implement the requested scope. Run focused tests and an appropriate
   negative control for a bug or new behavior. Keep existing assertions,
   reference results, asset boundaries and test registrations intact.
3. Publish the coherent PR early. Record a short change summary, affected
   surfaces, relevant test result/identity, CI link and remaining limits.
   Let Actions perform routine suites. It is fine to begin unrelated,
   nonoverlapping work in a separate checkout while CI finishes.
4. Review independently. Read the actual diff and evidence, not every
   historical report or the entire CI log. A successful developer test or
   CI job is evidence; independent judgment does not mean executing every
   test twice. Reproduce a new high-risk behavior or matching claim where
   its evidence needs independent confirmation, a discrepancy is observed,
   or the controls are insufficient. Review the delta after a fix, not the
   whole campaign again.
5. Require the relevant checks to pass on the reviewed candidate before
   merge. If a later main change or revision leaves the relevant inputs
   unchanged, document the direct comparison and carry the valid evidence.
   If integration affects those inputs, conflicts, dependencies or behavior,
   rerun the affected checks on the integrated tree. Don't rebase solely
   because unrelated main work landed. A failed, cancelled, missing or
   skipped required check is not a pass. Unknown relevance means include
   the check, or identify a concrete limitation for owner decision.

## Choose the relevant evidence

| Change | Minimum meaningful evidence beyond reviewing the diff |
|---|---|
| Prose, instructions, comments only (no generated or embedded input change) | Check affected links, accuracy and policy consistency; tracker CI if relevant. No private ROM, native rebuild, gameplay replay or release rehearsal. Broad automated CI may finish asynchronously. |
| N64 matching C, assembly, shared declarations, layout, compiler/linker or ROM inputs | Preserve scoped identities and previous verified digests; appropriate peer/contract controls and final three stock-identical ROM comparisons. Use retained prior reports rather than rebuilding the unchanged intake. Compare affected native/lift behavior if the change reaches it. |
| PS1 reconstruction or research | Affected executable, correspondence, overlay or trace checks using authorized inputs; do not rebuild the other console unless affected. |
| Byward machine, timing, lifter, shared ABI or execution | Relevant engine and native CI plus strict independent reference comparisons for affected paths; use both tapes/four stock modes for shared execution, timing or lifter changes. |
| Absolute Zero gameplay, SOUL, save/resource changes | Reproduce the changed behavior, check positive and negative paths and relevant stock/imported scenarios. Preserve save/profile bytes and migration where affected; use full campaign replays for shared campaign behavior. |
| Frontend, settings, presentation, audio | Relevant interaction, persistence, render or audio checks and native CI. Exercise installed/device paths when the change actually affects them. Do not rerun combat, stage or donor suites for a layout-only edit. |
| Archipelago or randomizer | Affected logic, real generator/server check when protocol/rules/configuration change, save/resume and relevant native workflow; avoid unrelated hosted multiplayer or ROM tests. |
| Shared build, CI, tracker, version or package infrastructure | Check affected paths and guard failure controls; prove preservation of the tests and outputs the infrastructure can change. Use applicable hosted matrix rather than duplicating it locally. For release-system changes, the read-only rehearsal remains required. |

These are evidence choices, not new mandatory checklists. Combine rows for
cross-cutting changes. Relevant existing specialist exceptions and controls
still apply. Full verification is appropriate for a broad change or genuine
uncertainty. Do not use a narrow category to conceal a dependency, regression,
or safety/asset risk.

## Mark and CI

CI does routine work independently. Monitor state transitions, not live
logs; avoid repeated polling and resending unchanged results. A ready
PR can receive technical acceptance while tests run, but distinguish that
from merge clearance. Only send an owner action when relevant final evidence
is ready, a policy decision is necessary, or the owner alone can unblock it.
Keep user-authorized event notifications; do not manufacture comments or
status updates for every checkpoint. Findings outside the assignment go in
a brief follow-up note or issue, unless they directly threaten this change.
Do not expand scope or perform unrequested fixes. The owner retains merge
authority; a reviewer who authored a PR must disclose that and not claim an
independent review of their own work.

## Releases and safeguards

The [official release procedure](../releases.md) remains unchanged: pinned
current main, full workflows with fresh verification, package safeguards,
checksums and explicit owner publication instruction. No draft PR or routine
merge authorizes a release. Never commit or upload original media, extracted
assets, private profiles, diagnostics or caches. Report limitations accurately.

For ordinary tasks, the PR description and tests are the handoff. Update the
central handoff or a campaign report only for substantial decisions, results
or unfinished work that future developers need.
