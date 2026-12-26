# Absolute Zero

## Repository changes

Read [source ownership](docs/architecture.md) and the [documentation index](docs/README.md).
Resolve N64 code through `config/functions.tsv` by scope and start, then
`tools/source_tree.py` by unique unit stem. Follow the resident, overlay,
multi-scope and include layout under `src/n64/`. Keep path moves separate
from grouping. Preserve profiles and digests, verify every peer and check
host tools, evidence links and fixtures when source ownership changes.
Follow [Atlas VII's verification policy](docs/engineering/verification.md).
Choose evidence for the actual diff and its dependencies, using the verified
merged baseline. Run targeted regressions while editing; let GitHub Actions
run routine build, test and tracker suites once. Do not duplicate a successful
check without a concrete reason. Record the tested revision, relevant checks
and limits in the PR. Reuse verified evidence only when its inputs remain
unchanged. Keep the [iteration guide](docs/engineering/iteration.md) and
[build targets](docs/targets.md) as tools, not universal checklists.
Never share private workspace caches.

Use [domain probes](tools/traces/README.md), the corresponding test package
and the [campaign archive](docs/README.md#campaign-archive). Keep original
media, derived assets and generated builds out of Git. Preserve the separate
PS1 and host workflows. Submit changes for independent review.

## Native engineering

Native code has two owners. [byward/](byward/README.md) is the engine: machine,
recovered C at run time, clock, renderer, devices, sound driver and lifter.
[absolute-zero/](absolute-zero/README.md) is the MKMSZ application on top of it.
The application depends on the engine and never the other way round. Nothing in
`byward/` may name MKMSZ, its functions or its addresses: the game passes them
as data or callbacks. The N64 build depends on neither. `python3
tools/boundaries.py` checks all three and runs in `make test` and CI. Put code
that a second game could use into the engine, with a test on synthetic data, but
only once something needs it there. Read
[the three parts](docs/architecture.md#the-three-parts) before moving a boundary.

Use [the device checklist](absolute-zero/RUN.md) for owner verification. Keep
placement rules and host-only fixtures separate from N64 and PS1 builds.
Preserve target layout assertions.
Check replays, timing and CTests when the change can affect them.
For GPU or input behavior changes, exercise the affected installed application
path and distinguish OS, graphics backend, container and physical device
results. Never infer display latency from a submission log. Include no game assets in packages or CI. Keep dependency
pins and notices with the native build. Owner approval is required before
introducing a project license or GPL dependency.

The application is Absolute Zero, its engine the Byward Engine and its
executable `absolute-zero`. Aurora names development campaigns only. Use the
two official SVGs (`absolute-zero/assets`, `byward/assets`) unmodified, and show
the Byward mark only on the engine splash. A new option is a row in
`absolute-zero/app/settings.c`, which both menus share. List every file that a
package may hold in `absolute-zero/package/contents.py`.

Presentation reads the state after a step and changes nothing in it. See
[Aurora VI](docs/campaigns/aurora/aurora6.md) before you touch the picture,
widescreen, sound requests or story pages. Menus and everything drawn over a
stage use the parts of `absolute-zero/app/style.h`, see
[Aurora VII](docs/campaigns/aurora/aurora7.md). [Archipelago](docs/archipelago.md) is
[Nexus I](docs/campaigns/nexus/nexus1.md): ids in `absolute-zero/archipelago/world/mkmsz/data.py` never change.

Follow [Atlas V](docs/campaigns/atlas/atlas5.md) for installation and menu changes.
Use `resources_load` for application game and donor data. Keep source
authentication separate from installed-view verification. Never package
`.azr` files, extracted fighters, local profiles or player YAML exports.
Preserve v1 migration and exercise [a cold restart without both images](absolute-zero/README.md#installation-and-player-files)
for resource changes. Keep movement cues quiet without changing random draws.
When changing player options, update the native editor and check its exported
files with the actual generator. Keep connection setup under Play.

[Sentinel I](docs/campaigns/sentinel/sentinel1.md) documents local error reports.
Record controlled stops before cleanup. Keep the engine's fault handler
independent of the game. Never forward arbitrary logs, network or text input,
player files, media, credentials or process memory to a report. Keep all
real reports out of version control. For combat and diagnostic changes see
[the private regressions](absolute-zero/README.md#failure-diagnostics-and-private-reproduction).

[Sentinel II](docs/campaigns/sentinel/sentinel2.md) keeps instant replays
separate from diagnostics and regression tapes. Keep clips and previews
local. When simulation or data contracts change, check the independent
simulation and format versions. Preserve offline playback with no profile
writes, guest memory snapshots or serialized host pointers.

For [campaign work](docs/campaigns/aurora/aurora5.md) select relevant
[private tests](absolute-zero/README.md#campaign-private-regression). Gate all
overlay calls and measurements on the loaded bank and PC. Keep the stock
texture group jobs. Live sound requests share gameplay randomness even
when muted. Keep the Sigma VI recording on its reference policy and
preserve the separate shared-randomness comparison. Use temporary storage
for save tests. Check installed audio when audio or packaging changes.
Keep the Sigma V regression and typed projections in `absolute-zero/practice/project.py`.
Preserve guest widths and byte order. With the owner's image read-only, select
headless or windowed replays and [private probes](docs/engineering/verification.md)
that exercise the affected behavior. For changes spanning campaign execution,
run all four stock modes; for a narrow Temple or actor change select the
relevant [Temple](absolute-zero/README.md#temple-private-regression) or
[actor and resource](absolute-zero/README.md#optional-comparison-with-the-original-instructions)
controls. Do not repeat unrelated probes or a successful equivalent run.
Explain the first divergence before changing expectations.
[Lifted recovered C](byward/lift/README.md) is generated in the build tree
from the matching sources. Prefer extending the lifter to hand bridges. Engine
variables and CMake options start with `BYWARD_`. The old `AURORA_` names are
refused.
For changes to stage execution, CPU semantics or lift generation that can
affect the reference tapes, run strict `lift_compare` for the affected tape(s);
use both for shared execution or lift changes. Refresh the [campaign
measurement](tracker/README.md#temple-execution) only when its inputs change.
When the build says that a layout describes another version of its source,
run [`derive.py`](absolute-zero/lift/README.md#where-the-rows-come-from) again.
Keep the media-free CTests and Night Signal window run in CI. Keep images, game
captures and private runs local. Distinguish projected function entries
from independent readiness, matching and physical device checks.

## Omega campaigns

Consult the [Omega handoff](docs/omega-handoff.md) for relevant technical
context. Update existing handoff sections when a significant result, blocker,
decision or unfinished assignment changes future work. Ordinary fixes need
only the PR description and relevant tests; no separate campaign report or
handoff duplication. Keep proposed work distinct from merged `main`.

## Project tracker

Follow [docs/tracker.md](docs/tracker.md). If metrics, evidence or supported
targets change, update canonical inputs and let tracker CI validate them.
Never hand-edit generated counters. State tracker impact or "Tracker: no
metric impact" once in the PR; no new receipt for unrelated work.

## Versioning and releases (Atlas IV)

[Release management](docs/releases.md) is Mark's responsibility when the owner
explicitly requests a release. No automatic publishing on merges, pushes,
PRs or schedules. Do not create a tag or GitHub Release merely because a
build or a review passed. Read the release procedure before dispatching
the workflow, preserve the exact tested main revision and all media-free
package checks, and keep original media, extracted assets and private
diagnostics out of distributions. For a release-system PR use the read-only
dry run; do not publish. Stable versions are SemVer (first intended v0.7.0);
the workflow selects the next stable version or accepts the owner's explicit
version. Mark reports the published release/checksums only after verification.
