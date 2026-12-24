# Absolute Zero

## Repository changes

Read [source ownership](docs/architecture.md) and the [documentation index](docs/README.md).
Resolve N64 code through `config/functions.tsv` by scope and start, then
`tools/source_tree.py` by unique unit stem. Follow the resident, overlay,
multi-scope and include layout under `src/n64/`. Keep path moves separate
from grouping. Preserve profiles and digests, verify every peer and check
host tools, evidence links and fixtures. Run `python3 tools/source_tree.py`.
Use [the build checks](docs/targets.md) with a retained baseline for source changes.
[CI](docs/engineering/ci.md) reuses a report only for identical non-Markdown inputs.

Use [domain probes](tools/traces/README.md), the corresponding test package
and the [campaign archive](docs/README.md#campaign-archive). Keep original
media, derived assets and generated builds out of Git. Preserve the separate
PS1 and host workflows. Submit changes for independent review.

## Native engineering

Use [native/](native/README.md) for the standalone CMake build and
[the device checklist](native/RUN.md) for owner verification. Keep the
C11 simulation, renderer boundary, placement rules and host-only fixtures
separate from N64 and PS1 builds. Preserve target layout assertions.
Check the replay digest, timing oracle and CTest. For GPU or input work,
execute the installed application and distinguish OS, graphics backend,
container and physical device results. Never infer display latency from
a submission log. Include no game assets in packages or CI. Keep dependency
pins and notices with the native build. Owner approval is required before
introducing a project license or GPL dependency.

The application is Absolute Zero, its engine the Byward Engine and its
executable `absolute-zero`. Aurora names development campaigns only. Use the
two SVGs in `native/assets` unmodified, and show the Byward mark only on the
engine splash. A new option is a row in `native/app/settings.c`, which both
menus share. List every file that a package may hold in
`native/package/contents.py`.

For [campaign work](docs/campaigns/aurora/aurora5.md) follow the
[private tests](native/README.md#campaign-private-regression). Gate all
overlay calls and measurements on the loaded bank and PC. Keep the stock
texture group jobs. Live sound requests share gameplay randomness even
when muted. Keep the Sigma VI recording on its reference policy and
preserve the separate shared-randomness comparison. Use temporary storage
for save tests. Run the installed Linux and Steam builds with `--check-audio`.
Keep the Sigma V regression and typed projections in `native/player/project.py`.
Preserve guest widths and byte order. With the owner's image read-only,
run `--rom "$ROM"` with `--campaign`, `--temple`, `--solo` and `--duel` in headless
`--verify` and windowed `--replay`. For Temple changes run the [full trace,
five retry comparisons and alternate inputs](native/README.md#temple-private-regression).
For actor, wait, contact or resource changes run the [private comparisons
and stress tests](native/README.md#optional-comparison-with-the-original-instructions).
Explain the first divergence before changing expectations.
[Lifted recovered C](native/lift/README.md) is generated in the build tree
from the matching sources. Prefer extending the lifter to hand bridges.
For stage, runtime or lifter changes run `lift_compare` with
`AURORA_LIFT_VERIFY=strict` for both tapes. Refresh the [campaign
measurement](tracker/README.md#temple-execution) when its inputs change.
When the build says that a layout describes another version of its source,
run [`derive.py`](native/lift/README.md#where-the-rows-come-from) again.
Keep the media-free CTests and Night Signal window run in CI. Keep images, game
captures and private runs local. Distinguish projected function entries
from independent readiness, matching and physical device checks.

## Omega campaigns

Read [the Omega handoff](docs/omega-handoff.md) at intake. At the conclusion of every Omega campaign, update it in the closing PR, including research-only campaigns and early stops. Link the report, record what changed the next decision and leave a concrete restart point. Keep proposed work distinct from merged `main`.

## Project tracker

Before opening or updating every PR, read [docs/tracker.md](docs/tracker.md). If the PR affects tracker metrics or evidence, update the canonical data or receipts and run the documented tracker validation. Never hand-edit generated counters. State the tracker impact or "Tracker: no metric impact" in the PR. Preserve all existing verification and review rules.
