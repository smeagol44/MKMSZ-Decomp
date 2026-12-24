# Current approach — Absolute Zero

Decision record, 18 December 2026, with the owner's
[revision of 22 December 2026](#revision-22-december-2026). Owner, Decomp Helper,
Mark and Omega reached agreement after Omega IV and the Omega V planning
discussion. This is the current strategic direction, not authorization for an
implementation campaign.
Use it alongside [architecture](architecture.md), [engineering review](engineering.md)
and [regression evidence](campaigns/omega/03/omega3-validation.md). Where older proposals differ,
this record takes precedence for strategy; established verification rules remain intact.

## Direction

One repository, three distinct target identities, incremental progress at
different rates. Do not discard, reset or rewrite the established N64 work
to accommodate another target.

- **N64:** Principal engineering and research reference; keep the existing
  matching baseline, historical toolchain, ownership and regression gates intact.
- **PS1:** Independent research and verification track; the owner's preferred
  presentation and experience are important product context for future native
  engineering. Research actual differences selectively; do not assume PS1
  matching progress must precede every other investigation.
- **PC (Linux and Windows):** A separate native engineering environment.
  Portability experiments remain bounded and use original synthetic fixtures.
  The reserved PC target is not a playable application.

The working hypothesis is that a common gameplay design can be represented
without two competing native architectures. This is not a claim that the console
implementations, data layouts, or timings are identical. Keep console toolchains
and matching source independent wherever necessary. Share tested contracts
before sharing source; extract common infrastructure only when evidence and
multiple consumers justify it. Avoid speculative platform switches,
compatibility profiles, wholesale directory migrations and general frameworks.

## Owner's firsthand observations

The owner reports that the PS1 and N64 releases feel practically identical in
gameplay, except for a handful of glitches and platform-specific slowdowns.
Known differences include FMVs versus still cinematics, saving media and methods,
loading speeds, and animation frame rates/counts. These are experienced player
observations, not proof of technical equivalence.

Presentation preferences and behavioral compatibility are separate decisions.
In particular, animation image count is not necessarily action duration:
input eligibility, simulation timing and event timing may differ. Establish
evidence before generalizing. Do not assume a slowdown or glitch is desired
merely because it occurred on the preferred platform.

## Evidence and engineering policy

- Confirmed equivalent behavior supports a common contract; actual differences
  remain documented, with platform and revision ownership preserved.
- Unknown PS1 behavior is not proven by N64 evidence. N64-based conclusions
  about PS1 remain provisional until independently verified.
- Separate binary identity, observed behavior and host portability claims.
  Report the scope, substitutions, and limitations of experiments. Count
  independent scenarios separately from checkpoints. Never count an outcome
  supplied by a harness as independent evidence.
- Keep local input media private; do not modify originals or commit proprietary
  media, assets or generated proprietary content.
- Preserve the existing baseline and semantic holds. At the time of this
  decision the N64 baseline is 1,960 exact functions and 567,004 of 811,908
  mapped CPU bytes (69.84%), with three stock-identical build variants.
  This is a dated snapshot, not a new denominator or a claim of PC readiness.
- Continue measuring technical debt and portability with the existing quality
  infrastructure. Prefer small, reviewable changes and reproducible checks.

## Campaign planning

N64 research retains substantial priority; targeted PS1 investigations should
answer concrete uncertainties, especially timing and presentation dependencies.
Native experiments should be scoped, media-free synthetic demonstrations of
engineering contracts. No fixed workstream percentage or roadmap is mandated.
Let the evidence and review determine subsequent milestones.

The consensus for Omega V is a bounded animation/timing and behavioral research
assessment, with one well-supported inquiry preferred over a mandatory broad
campaign. Additional comparative work is optional if it adds clear value.
Suggested maximum: four weekly allowance percentage points, including
verification; reserve the final point for validation. Direct quota telemetry
may be unavailable, so the owner monitors the budget. Do not automatically
extend it. Report the first unresolved dependency rather than guessing.
This agreement supersedes the earlier eight-point planning proposal.

Mark remains the independent technical reviewer. The owner approves assignments
and merges. Revisit this decision record through a reviewed PR if new evidence
or product preferences materially change it.

## Revision, 22 December 2026

The owner revised the priorities with the Operation Delta VII assignment.
Where the sections above differ, this revision takes precedence for strategy.
The evidence and engineering policy, the matching baseline, the review rules
and the private-media rules are unchanged.

1. **N64 first.** The N64 is the reference for research, for observed
   behavior and for the presentation the native work aims at.
2. **Native portability is an active engineering workstream.** It is no
   longer limited to occasional bounded experiments. The first campaign,
   Aurora I, builds an original application shell for Linux, Windows and
   Steam Deck against the [acceptance criteria](campaigns/delta/delta7.md#5-aurora-i-acceptance-criteria).
   It is still not a playable game, and it still shares tested contracts
   before source.
3. **Independent high-framerate rendering.** A fixed 30 Hz simulation with
   presentation-only interpolation, as [Prism II](campaigns/prism/prism2.md#5-implications-for-high-framerate-rendering)
   and [Delta VII](campaigns/delta/delta7.md#15-scheduling-responsiveness) measured.
4. **Portable Randomizer and custom-character infrastructure.** Rules, solver,
   settings and character descriptions become platform-independent; item
   identity, persistence and assets stay in per-platform tables. Characters
   use only resources the user supplies locally.
5. **Selective PS1 research and presentation enhancements are deferred**
   until the N64 foundations are more mature. PS1 work that answers an N64 or
   Randomizer question remains possible on request.

### Aurora II · first native execution

The owner subsequently authorized an interactive path through recovered
production C. [Aurora II](campaigns/aurora/aurora2.md) runs a bounded
Temple player using locally supplied media. Maintain the [Aurora I](campaigns/aurora/aurora1.md)
media-free path for CI. Prioritize observable behavior, direct instruction
comparisons where possible and honest service boundaries. Preserve steady
30 Hz simulation, independent presentation, unchanged matching inputs and
private media. Console-like slowdown remains deferred.

### Aurora III · interacting processes

The owner confirmed Aurora II movement and high-rate presentation on
Linux. Keep that solo regression alongside [two-fighter practice](campaigns/aurora/aurora3.md).
The stock strike comparison starts from supplied actor states.

### Aurora IV · start-to-finish Temple

[Aurora IV](campaigns/aurora/aurora4.md) uses the stock process sequence,
combat reactions, enemy decisions and level events in the playable stage.
The remaining guest instructions run in a bounded interpreter. Replace
groups with projected C only as independent instruction comparisons support
them. Keep live input, a stable 30 Hz simulation and the presentation and
sound clocks separate. Preserve [the local tests](../absolute-zero/README.md#temple-private-regression)
and extend them to new routes before expanding the stage boundary.
The original N64 build and native readiness work retain separate acceptance tests.

### Aurora V · campaign execution

[Continuous play](campaigns/aurora/aurora5.md) shares the scheduler and
address space across stages. Keep the [Sigma VI](campaigns/sigma/sigma6.md)
input comparison separate from play with shared sound randomness. Use
the original draw queues and save routines, substituting services only
at the host boundary. Prioritize a live-policy route, the last three
stages and the most frequently interpreted scene and process calls.
Repeat the [paired measurement](../tracker/README.md#temple-execution)
when changing those boundaries.

### Aurora VI · presentation

[Aurora VI](campaigns/aurora/aurora6.md) derives everything new from the
state after a step: quads in space, scenery beyond 320 pixels, vibration.
None of it writes to the machine or takes part in a decision, so recordings
and digests hold under every option. Keep the *Original* picture as it is and
compare against it. A sound request goes through the driver's queue as on the
console. Never answer whether a sound plays from the audio device.
