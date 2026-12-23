# Absolute Zero tracker — agent maintenance contract

This policy is subordinate to all existing matching, evidence, provenance, review and private-media rules.

The tracker is a view of verified project work, not an independent progress ledger. Update canonical evidence before the tracker. Not every PR needs a new metric or a UI change.

## 1. Rule for every PR

**Before opening or updating a PR, check whether it affects any tracker metric, evidence state or supported target. If yes, update the relevant canonical inputs or narrow evidence receipt and run the documented tracker generator/validator. If no, state "Tracker: no metric impact" in the PR. Never hand-edit counters or generated output.**

This must be a small part of normal PR workflow, not a separate assignment or permission to bypass existing verification requirements. The public site publishes from merged main only; PR previews are labeled as proposed.

## 2. Sources of truth

- Matching: config/functions.tsv and reviewed mapped layout (config/layout.tsv, config/files.tsv, config/overlays.tsv; tools/layout.py).
- Known SDK/context: config/sdk.tsv, config/sdk_external.tsv, config/context.tsv, and config/sdk_overlap.tsv for routines that are also local C; deduplicate aliases and never double-credit the local matched SDK queue.
- Milestones: docs/progress-history.tsv and tools/progress_dashboard.py. Keep historical rows, actual PR numbers and denominator semantics. Do not create a parallel history ledger.
- [Semantic reviews](semantics.md) use config/semantics, config/contracts and config/semantic-renames.tsv. Naming is independent of classification. Semantic checkpoints have no matching credit.
- Census: config/census.json and existing census generation; distinct candidate roots, reviewed extents, evidence categories and remaining gaps.
- Verification, quality, PS1, PC and research: existing reports/ledgers/receipts. Record measurement method, target and verified revision. Historical reports are not current tests.
- Tracker-specific versioned records only for missing structured data. Do not duplicate authoritative data manually.

## 3. What to update

| Change | Required action |
|---|---|
| Matching manifest, semantic review, scoped rename or shared contract | Follow [the review standard](semantics.md). After manifest, classification or migration changes run `python3 tools/semantics.py --record "LABEL"` once per checkpoint and verify the tracker. Regenerate README tooltips after renames. |
| Exact C promoted, removed, extent changed or status changed | Update verified manifest under project rules, reconcile census and prior digests; run normal build checks; update verified milestone according to existing process; regenerate dashboard/treemap and validate tracker. Report net function/byte change. |
| Layout, overlay or denominator | Require evidence, validate partition, document denominator/ownership change and historical comparability. Preserve scoped identities. |
| SDK/context catalogue or alias | Update actual catalogue/evidence and composition; no external SDK matching credit. After promoting library C, refresh both SDK tables with `python3 tools/sdk_library.py ROM --ultra PATH --record`. |
| New PS1/Midway correspondence, behavioral evidence or engine contract | Update appropriate evidence report/ledger; include confidence and scoped identity; adjust opportunity backlog to exclude already promoted functions. No matching gain for research alone. |
| Semantic hold created/cleared or retested | Update reason, disposition, scoped function, evidence and impact bytes if known. Honor existing holds until independent evidence resolves them. |
| Compiler constraints, quality, ABI or portability | Update relevant audit receipt when actually measured; note tool/compiler/flags, SHA and limits. Compare only like methodology. |
| Test/CI/build executed | Record actual pass/fail/skipped/error, suite/method, tested SHA/tree and time if known; distinguish media-free, private-media, synthetic and full-system verification. Not run is not passed. |
| Native PC experiment | Record bounded results and dependencies; don't claim native gameplay readiness without actual evidence. Proposed by [Delta VIII](campaigns/delta/delta8.md), pending the owner's approval: when a campaign changes what compiles, links or is behavior-verified on a host, add a native readiness row with `python3 tools/native_readiness.py --at LABEL:PR:SHA` for the merged tree. Delta IX adds the same proposal for the dependency core: `python3 tools/dependency_core.py --at LABEL:PR:SHA`. Delta X adds it for platform foundations: `python3 tools/platform_foundations.py --at LABEL:PR:SHA`. |
| Tracker UI/schema/generator/deploy | Run tracker tests and local preview, update maintenance instructions if semantics/commands change. Preserve backwards compatibility or document migration. |
| Unrelated/docs-only | Usually "Tracker: no metric impact." No duplicate history rows or expensive private-media reruns merely for tracker. |

After rebase onto current main, rerun applicable verification and regeneration. Do not overwrite merged milestone history or stale other agents' work.

## 4. Evidence rules

- Exact count = maintained verified match records; bytes = nonoverlapping half-open extents within scope. The matching denominator is mapped CPU/asm bytes, not whole ROM or estimated function count.
- Overlay VMAs can repeat. Scope + address identity is mandatory. All mapped bytes accounted once. Unresolved intervals are not necessarily functions.
- Production credit only after usual semantic, boundary and exact-link verification. Isolated exact trials or probable correspondences remain evidence outside coverage.
- Keep external SDK, jump vectors, assets and other noncredited partitions distinct. Preserve original behavior and all existing promotion rules.
- Test/verification receipt specifies tested revision or input/tree identity, command/method, result and evidence link. Historical result may be shown as last-known with date/SHA, not as current pass.
- Independent behavioral scenarios and checkpoints are different; do not count checkpoints or harness-supplied outcomes as independent evidence. Separate static, runtime, synthetic and comparative evidence.
- Unknown uses null/not measured; zero means a verified zero. Never invent dates, original symbols, review states, total functions, costs, quota or ETA. No overall platform-average completion score.
- Keep N64, PS1 and PC separate; track sector re-encoding honestly and PC synthetic/native research as experiments.
- No proprietary binaries, source/asset dumps, secrets, paths or personal usage/cost data in Git or public output. Public effort data requires explicit owner approval.

## 5. Structured receipts

Reuse canonical records first. For missing structured metrics, follow implementation schema: stable ID/kind; target/scope; evidence status/result; unit/value or null; tested commit/tree or documented input identity; method/tool version; UTC observed time if known; source report or PR link; limits and uncertainty. No brittle scraping of arbitrary prose. Deduplicate by stable identity; update statuses only when evidence changes. Never set current SHA because an old report exists.

## 6. Every PR: commands/checklist

Run from the repository root with Python 3.11+ and Git. See the [site documentation](../tracker/README.md) for source mappings, receipt formats, preview and deployment.

1. Review latest merged main and identify tracker impact.
2. Run project-specific required checks. For matching changes, retain existing three-ROM, growth, census, digest and semantic verification rules. For docs-only/UI changes, don't claim tests not run.
3. For a verified milestone follow the existing dashboard process. Record a genuine new milestone with `--record` and `--pr` using the real name and number. Preserve existing rows. Regenerate both README graphics when their inputs change.

   ```sh
   python3 tools/progress_dashboard.py
   python3 tools/progress_dashboard.py --check
   ```

4. Validate an affected tracker, run its tests and build the static preview. Never commit the generated directory. UI changes should also run the [Chrome smoke test](../tracker/README.md#browser-checks).

   ```sh
   python3 tools/tracker_data.py --check
   PYTHONPATH=tools python3 -m unittest discover -s tests -p 'test_tracker*.py' -v
   python3 tools/tracker_data.py
   ```

5. Review diff for correct metrics, provenance, no private data, no unrelated churn. Rebase if required and repeat checks.
6. Add tracker summary to PR description; submit for Mark's independent review, do not merge without owner approval.

Keep ordinary tracker generation cheap and ROM-free. Optional GitHub metadata collection tolerates network failure. Expensive audits remain separate evidence-producing steps; last-known values may remain stale.

## 7. PR description examples (illustrative only)

- Tracker: +12 exact functions, +3,280 verified matching bytes; manifest/history and generated visuals synchronized; tracker validation passed.
- Tracker: +3 independently supported PS1 pairs; no matching growth; linked evidence; tracker validation passed.
- Tracker: quality receipt refreshed at tested SHA; matching unchanged; full ROM checks not run for this documentation-only change.
- Tracker: no metric impact.
- Tracker: canonical evidence updated, tracker validation blocked by [reason]; not ready for merge.

## 8. Publication and recovery

Publish validated main snapshots only. Core invariant failure or broken site build blocks deployment; retain last good published dashboard clearly dated. Missing optional data displays unknown and does not fail the rest of the page. Fix canonical data/generator or schema in reviewable PR; preserve audit history. Do not silently rewrite counters or loosen matching rules.

## 9. Project-wide policy

The repository entry points are [AGENTS.md](../AGENTS.md) and the [PR template](../.github/pull_request_template.md). For projects that keep their instructions outside the repository, include the same rule in the governing `main.md`.

> Project tracker: Before opening or updating every PR, read docs/tracker.md. If the PR affects tracker metrics or evidence, update the canonical data/receipts and run documented tracker validation (never hand-edit generated counters). State tracker impact or "Tracker: no metric impact" in the PR. Preserve all existing verification and review rules.
