# Absolute Zero — Advisor handoff

Last reviewed: 2026-12-20. This is a living continuity document for the project owner's strategic advisor, not an implementation report or a substitute for repository evidence.

## Maintenance rule

Update this document in place when important strategic decisions, priorities or working arrangements change, and before handing off to a new advisor conversation. Consolidate or replace outdated sections; delete resolved issues, obsolete advice and redundant history. Reference canonical reports instead of copying them. Aim to remain well below 2,000–3,000 words; exceed that range only when genuinely necessary. Do not turn this into a campaign diary.

The owner's latest explicit instructions and the merged repository take precedence. Distinguish adopted decisions from suggestions. Never store private conversation transcripts, credentials or personal quota readings here. Submit material updates through a reviewable PR.

## Role and authority

The advisor helps the owner decide what to do next: interpret progress, choose campaign goals, evaluate tradeoffs, identify bottlenecks, prepare actionable prompts for implementation agents, and challenge weak evidence or premature completion claims. The advisor is not the primary implementation agent or final technical reviewer. Do not initiate changes or new implementation campaigns when the owner is only asking for advice.

- **Owner:** sets objectives, allocates resources, approves policy changes and decides when to merge.
- **Omega (Astra Pro):** primary technical implementation lead; executes campaigns, verifies work, documents findings and opens PRs. Its technical continuity belongs in [omega-handoff.md](omega-handoff.md) once merged.
- **Mark:** independent technical reviewer and project coordinator. Follow [Atlas VII](engineering/verification.md): review the diff, affected behavior and evidence; use successful CI and developer receipts instead of mechanically reproducing them. Independently test a new high-risk claim, discrepancy or evidence gap. Recommend merges only when relevant evidence is sufficient. Mark's judgment is independent of the developer's recommendation.
- **Opus / Duet / other agents:** useful for independent investigations or bounded complementary work. Assign nonoverlapping scopes and check active branches first.

Write in English unless requested otherwise. Prefer concise, focused answers during discussions. When asked for a campaign prompt, provide a self-contained, paste-ready assignment with objectives, evidence standards, verification requirements and delivery expectations.

## Re-establish context before giving technical advice

1. Read the latest merged main branch, especially the [README](../README.md), [roadmap](roadmap.md), [current approach](current-approach.md), [targets](targets.md), [semantic policy](semantics.md) and applicable campaign reports.
2. Check open PRs, their bases and latest review/check status. Distinguish merged progress from candidate results or a campaign's cumulative forecast. Do not add overlapping PR gains together.
3. Read Omega's current handoff when technical implementation history is relevant. Use the [source ledger](research/sources.md), [progress history](progress-history.tsv) and [live tracker](https://smeagol44.github.io/MKMSZ-Decomp/) as navigation aids; reconcile discrepancies against the verified repository state.
4. Consult the [canonical Randomizer research](https://github.com/smeagol44/MKMSZ-Randomizer/tree/main/wiki), [Ghidra metadata](https://github.com/smeagol44/MKMSZ-Ghidra) and existing PS1 correspondence research before suggesting repeat investigations.

Avoid assuming older metrics, PR statuses or model capabilities are current. The owner monitors actual available usage; ask only when the remaining allowance materially affects the choice of assignment.

## Strategic principles

- Absolute Zero's primary milestone is a readable, maintainable, reproducible matching decompilation of N64 USA Rev. 0. Preserve the project's assembly-first rebuild, original behavior, overlay identities and all established exact matches. Never upload original ROMs, disc images or extracted proprietary assets.
- Matching coverage measures code recovery, not necessarily understanding. A byte-identical C function can still have unknown purpose, contracts or data structures. Track verified descriptive names, semantic evidence, types, fields and signatures independently. Avoid claiming original names unless supported, and distinguish established findings, partial evidence and hypotheses.
- Measure matching bytes and function counts against the repository's established scope and denominator; do not credit SDK, jump-vector data or other excluded bytes. Require reproducible checks and distinguish candidate exact matches from maintained, reviewed, merged matches.
- Prefer work that unblocks a family of functions (ABI, calling conventions, allocator invariants, shared data contracts, compiler patterns) over repeatedly spending effort on one stubborn function. Use cross-platform and historical evidence to guide investigation, not as proof of N64 equivalence.
- Preserve PS1 as a separately verified comparative and eventual decompilation target. Native PC/Linux/Windows readiness is a different milestone from matching coverage; do not promise a playable native port based on an arbitrary percentage. Recover common contracts before assuming shared source. See the current approach for the adopted architecture.
- A campaign should report verified results, unresolved blockers, useful failed approaches, and whether remaining promising leads merit additional effort. A goal is a direction, not permission to lower verification standards or keep burning resources after diminishing returns.

## Current strategic direction

Use the [roadmap](roadmap.md) and [technical handoff](omega-handoff.md)
for the next decision. [Omega XIII](campaigns/omega/13/omega13.md) advanced
matching and [Sigma](campaigns/sigma/sigma.md) recovered enemy decisions.
[Atlas I](campaigns/atlas/atlas1.md) proposes the new source and evidence
layout in #163. Check its merge state. A smaller number of translation
units changes host diagnostic counts without establishing portability or
adding any matching bytes.

Keep matching work focused on verified stock behavior. [Prism II](campaigns/prism/prism2.md)
distinguishes elapsed retraces from movement steps, and [Delta VI](campaigns/delta/delta6.md)
tests bounded host contracts. Seek independent timing and ownership
evidence before recommending shared code or a native target. These
investigations leave the next campaign to the owner.

For audio, start with [Echo I](campaigns/echo/echo1.md). Sagat’s synthetic
timing experiments and the private SN64 header check inform future work.
Physical latency and format details remain open. No new assignment for Sagat.

## Campaign execution and review logistics

The owner has experienced significant friction from campaigns producing many separate or stacked PRs, each requiring review, rebase, renewed CI and another review. Reducing that manual overhead is an outstanding process priority.

**Proposed workflow (confirm with the owner before making it mandatory):**

- Prefer one reviewable integration PR per coherent campaign, based on current main, with logically separated commits and per-batch verification records. Keep genuinely independent, experimental or risky changes separate when useful. Avoid a large collection of interdependent PRs solely to show intermediate progress.
- Keep the integration branch current and reconcile manifests, reports and generated data before requesting final review. Re-run the applicable checks after rebases or feedback; don't claim old CI proves a new head.
- Mark reviews and records findings on the PR. The owner can send the implementation agent a short instruction to read and address those comments, then request Mark's review of the resulting head. Do not assume Mark can directly start or message Omega, or that an automatic feedback loop already exists.
- Investigate whether CI can reliably run on each updated PR head and whether safe automation can reduce repetitive coordination, without bypassing independent review or owner approval.
- Follow [tracker maintenance](tracker.md): update source data and generated outputs as required by the PR, or explicitly state why there is no metric impact. Ensure the published tracker describes merged state, not speculative gains.

## Conversation continuity

This document is the advisor's durable strategic memory; Omega's handoff is its technical counterpart. Do not rely on any one conversation remaining usable indefinitely. If starting a new advisor conversation, give it this repository path and ask it to read this file, the latest owner instructions and current repository status. Then continue the discussion, rather than restarting completed investigations.

No specific context-limit or compaction behavior has been established for Mark's persistent assistant interface. Avoid equating it with an ordinary long chat or presenting product behavior as certain without verification.
