# Absolute Zero

## Repository changes

Read [source ownership](docs/architecture.md) and the [documentation index](docs/README.md).
Resolve N64 code through `config/functions.tsv` by scope and start, then
`tools/source_tree.py` by unique unit stem. Follow the resident, overlay,
multi-scope and include layout under `src/n64/`. Keep path moves separate
from grouping. Preserve profiles and digests, verify every peer and check
host tools, evidence links and fixtures. Run `python3 tools/source_tree.py`.
Use [the build checks](docs/targets.md) with a retained baseline for source changes.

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

For [Aurora II](docs/campaigns/aurora/aurora2.md), select production
definitions through the global matching manifest and review each change
in `native/player/project.py`. Keep generated includes in the build tree.
Use the owner's clean image locally, read-only. Run both `--verify` and a
windowed `--replay` with `--rom`. Compare player changes against the
[bounded instruction test](native/README.md#optional-comparison-with-the-original-instructions)
and explain any first divergence before updating expectations. Also run
the separate media-free replay. Record which services were replaced,
which projections ran and which hardware remains untested. Keep images,
game captures and private runs out of CI. Entry counts never establish
new matches or independent readiness credit.

## Omega campaigns

Read [the Omega handoff](docs/omega-handoff.md) at intake. At the conclusion of every Omega campaign, update it in the closing PR, including research-only campaigns and early stops. Link the report, record what changed the next decision and leave a concrete restart point. Keep proposed work distinct from merged `main`.

## Project tracker

Before opening or updating every PR, read [docs/tracker.md](docs/tracker.md). If the PR affects tracker metrics or evidence, update the canonical data or receipts and run the documented tracker validation. Never hand-edit generated counters. State the tracker impact or "Tracker: no metric impact" in the PR. Preserve all existing verification and review rules.
