# Absolute Zero project tracker

The [Pages dashboard](https://smeagol44.github.io/MKMSZ-Decomp/) reads a static snapshot of this repository. The README graphics are the fallback. See the [PR checklist](../docs/tracker.md) before changing any input.

## Decompiled

The overview credits matching C plus externally reproduced SDK routine bytes without local C.
Eligible bytes are mapped CPU bytes less maintained assembly (including startup) and the
census `zero_candidate` bytes, including library padding. See the
[SDK audit](../docs/campaigns/omega/18/omega18.md) for the remaining unexplained zero words.
Only exact equality displays 100%. Missing SDK evidence leaves the gauge unavailable.
Matching C, scope rankings and matching history keep their original full mapped denominator.
This measures source recovery independently of native execution and semantic review.

## Local preview

Use a Git checkout at the repository root with Python 3.11+ and Git. The generator has no third-party dependencies. It reads the reviewed metadata and tracked file names. No game, external SDK, compiler, network access or historical archive is needed.

```sh
python3 tools/progress_dashboard.py --check
python3 tools/tracker_data.py --check
PYTHONPATH=tools python3 -m unittest discover -s tests -p 'test_tracker*.py' -v
python3 tools/tracker_data.py
python3 -m http.server 8000 --bind 127.0.0.1 --directory build/tracker
```

Open [the preview](http://127.0.0.1:8000/) or open `build/tracker/index.html` directly. Keep all seven assets together. Never commit `build/`. For deterministic output set `SOURCE_DATE_EPOCH=$(git show -s --format=%ct HEAD)` in the generator's environment and omit `--github`. The preview includes working tree edits and shows the checkout SHA. Add new C files to the Git index before running it.

Select a scope label, ranking row or scope menu to zoom. Search full hex addresses to find the containing half-open range in every applicable bank. Filters dim excluded areas without changing tile weights. Select a tile to retain the details and source link. Use arrow keys on the map to move through filtered entries in table order and Enter to reach the selected row. The explorer exposes the same intervals without needing to hit a tiny tile.

## Semantic recovery

The overview links to a separate semantic dashboard. Its denominator is the set of exact C matches, including the local queue once. The naming and understanding filters work independently. An assigned name can still lack a review. An address label can carry an established contract. Each function contributes its full byte extent to exactly one level. The group view covers reviewed subsystem membership, with all remaining functions in Unassigned. It does not estimate total subsystem size.

Choose **Understanding** in the code map to recolor tiles without changing areas, filters, zoom or selection. Outside matching C has its own color. Select a function to see its scoped address, source, name provenance, previous spelling if applicable, contract, limits and evidence where available. The search includes previous names and contract text. Selecting a name category, evidence level or group in Semantic recovery starts a fresh map search.

Use [the review standard](../docs/semantics.md) to add evidence and record a semantic checkpoint. The history starts with the first measured snapshot. An intake count of zero established or partial reviews says only that no entries had been recorded in this ledger yet. Matching history stays separate.

## Browser checks

With Google Chrome installed, run the same smoke test as CI in a Python environment with Playwright.

```sh
python3 -m pip install playwright==1.55.0
python3 tracker/browser_test.py
```

For a local run without Google Chrome, use `python3 -m playwright install chromium --only-shell` and `TRACKER_BROWSER=chromium python3 tracker/browser_test.py`. CI uses Chrome.

The test serves local files through intercepted requests under the repository subpath, rejects remote resource requests, checks console errors, keyboard and touch interactions, and opens the build offline. Layout captures stay under `build/screens`, outside the public directory.

## Data contract

Schema 1 is emitted by [tracker_data.py](../tools/tracker_data.py) as `window.SNAPSHOT` in an external script. The page uses local classic scripts so file previews work without fetch. The generator validates the core fields on every build. Bump the schema and document a migration here for incompatible changes. Generator 1.1 adds semantic fields. Generator 1.2 adds the optional `portability` field. Generator 1.3 adds the optional `native_readiness` field. Generator 1.4 adds the optional `dependency_core` field. Generator 1.5 adds the optional `platform_foundations` field. Rebuild all offline assets together when upgrading from 1.0. Use null for an unobserved value. Counts of zero require an actual empty set or measured zero.

| Field | Meaning and authority |
|---|---|
| `schema_version`, `generator_version`, `repo`, `sha`, `committed`, `generated`, `published` | Contract and generator versions, Git source, UTC commit and generation times, merged-main build flag. Generation time is independent of verification time. |
| `coverage`, `history` | `count` exact functions, `size` credited bytes and `total` mapped CPU bytes from [progress_dashboard](../tools/progress_dashboard.py). `maintained` counts all maintained C records. Each [milestone](../docs/progress-history.tsv) keeps its denominator and nullable PR. The last row must reconcile. Δ is the change from the previous row in ledger order, including negative changes. The first is a baseline. |
| `scopes`, `map`, `composition` | [Canonical partition and layout](../tools/progress_treemap.py). Each tile is identified by scope ID and [start, end) in numeric VMAs. `box` and `zoom` are x, y, width, height in the map coordinate system. Status counts use bytes. Startup belongs to resident and appears in other mapped bytes. Only maintained matches earn credit, including the local SDK queue once. |
| `semantics` | [Semantic measurements](../tools/semantics.py) supply function counts and matching bytes for each level, descriptive and address-based counts, groups by scope and subsystem, counts of documented types, fields and signatures, and [checkpoints](records/semantic-history.tsv) in ledger order. The history table shows the newest first. The named column always counts functions. |
| `scopes[].tiles[].semantic` | Present only on exact matches. Review level, naming category, origin, subsystem, evidence path, behavior, limits and previous name are joined by scope and start. Descriptive names are project assignments. Neither a shared engine name nor an exact byte match authenticates an original symbol. |
| `storage` | [Layout](../tools/layout.py) in bytes. CPU includes startup. Data includes resident data regions, overlay data tails and the file table. Resources include remaining file packages and audio banks. Header, boot and RSP include the named RSP windows. Fill and unknown remain separate. These are storage regions, independent of which build generated the bytes. |
| `census`, `checks` | The reviewed [census](../config/census.json) total and SDK alias counts. Census byte sums, reviewed totals, digest **keys** and static graphics are checked here. Only the separate private workflow can recompute the census from media and verify compiled digests, growth and ROMs. |
| `inventory`, `constraints`, `switches` | Tracked src files, manifest units and the legacy count of bare `func_XXXXXXXX` labels. The naming widget uses the broader semantic spelling test, including overlay prefixes. The structured [constraints table](../docs/register-constraints.md) is joined by scope and address. Counts cover whole functions. Vector sizes are four bytes per [entry](../config/switches.tsv). |
| `pickup` | [Callbacks](records/callbacks.tsv) are the scoped name projection of the stock stage records. Add the six explicit entries from [progress.py](../tools/progress.py) and rejoin the manifest. [Task 5](../docs/campaigns/tasks/task5.md) documents the bounded panel. With private inputs, compare the projection after `make census` using `cut -f10,11 build/pickups.tsv` and deduplicate the body by owner and name. |
| `holds`, `pairs` | Read literal NOTES in [gap_audit.py](../tools/gap_audit.py) without importing a toolchain. [Trial sizes](records/trials.json) are scoped exclusive ranges from [Omega VI](../docs/campaigns/omega/06/omega6.md), the [selector table](../docs/campaigns/omega/02/omega2-parameters.md), [Omega X](../docs/campaigns/omega/10/omega10.md) and [Omega XII](../docs/campaigns/omega/12/omega12.md). For X and XII, use the exclusive bytes in the ROM-backed gap audit for each annotated hold. Some are contract investigations without a matching C trial. Exclude the two 36-byte Fire tails. The original [PS1 panel](../ps1/panel.tsv) and [expansion](../ps1/task3/expansion.tsv) are historical. Current opportunities must fit wholly inside one unresolved range. Exclude overlaps and flag holds, including reservations. These are research leads only. |
| `sdk` | [external_sdk.py](../tools/external_sdk.py) splits the mapped CPU bytes into game code and the SDK library. Bytes reproduced from [external sources](../config/sdk_library.json) and matching C are separate measurements. Library routines held as local C stay in `coverage`. The recorded comparison needs private inputs. |
| `receipts` | [Historical evidence](records/evidence.json) records the tested revision, method, report or PR and results. Build keys are ROM variants. Test fields count unittest outcomes at the recorded run and UTC time. Refresh from the final summary of a completed run, never its job status alone. Audit fields count groups, sites or rejected units as labeled, with host columns ordered -m32, -m64. Behavioral and Midway rows link the campaign, method and limits to the report. Observation times are unknown unless stated. |
| `portability` | [Repeated host diagnostics](records/portability-history.tsv) written only by [portability_history.py](../tools/portability_history.py). Each row applies one named method to one recorded milestone's tree: rejected units at -m32 and -m64, units rejected only by layout assertions, host object failures, register bindings, deduplicated cast sites and the [layout probe](../tools/layout_probe.py) against the pinned target compiler. Rows with different methods are not comparable. These are diagnostics, not native functionality. See [Delta IV](../docs/campaigns/delta/delta4.md). |
| `native_readiness` | [Native readiness ladder](records/native-readiness.tsv) written only by `tools/native_readiness.py --at`. Each row measures one merged tree with one named method, at -m32 and -m64: units that compile unmodified, units that compile under the host profile (register bindings and barrier clobbers removed, layout assertions neutralized, in a temporary copy), link-closed units whose transitive references resolve to compiled C, target data or the host runtime, units in the GNU ld link of that set, link-closed units with no hazard or platform flag, and units behavior-verified by the measured tree's own fixtures. It also records the largest mutually dependent core and what it needs, cross-unit declaration mismatches found by GCC LTO and records whose host layout differs from the Clang o32 target. Nothing but the fixtures is executed. Units at a level are not a percentage of a port. See [Delta VIII](../docs/campaigns/delta/delta8.md). |
| `dependency_core` | [Dependency core](records/dependency-core.tsv) written only by `tools/dependency_core.py --at`. Each row measures one merged tree with one named method: units that compile under host profile v1 and v2 (generated prototypes), Delta VIII's unit core and its needs reclassified by address into game code, platform routines, runtime helpers and C99 units, the core measured per function and what it needs, exact functions link-closed with nothing supplied, with the platform layer, at the portability ceiling and with everything, the game functions still referenced, declaration disagreements and hazards, units whose code depends on a 64-bit layout difference per record and per member, and whether every unit links in one `--no-undefined` executable with classified placeholders. Nothing is executed. Platform identities come from [platform_identities.tsv](../experiments/delta9/platform_identities.tsv). See [Delta IX](../docs/campaigns/delta/delta9.md). |
| `platform_foundations` | [Platform foundations](records/platform-foundations.tsv) written only by `tools/platform_foundations.py --at`. Each row measures one merged tree with one named method: host ABIs measured, those whose records equal o32, units that compile with every layout assertion in force (the smallest count over those ABIs, and x86-64), full-tree links at those ABIs, records that move at 64 bits, the compatibility layer's keys, labels linked to it and platform placeholders left, exact functions link-closed with nothing, with the layer and at the portability ceiling, declarations rewritten by host profile v3 and the hazards, LTO mismatches and WebAssembly call mismatches before and after, record accessors and native reads compared, the ABIs on which the layer and production probe ran, and the division-helper inputs and inexact quotients. The layer, checks and oracles come from the recording checkout. See [Delta X](../docs/campaigns/delta/delta10.md). |
| `activity` | Optional `--github` takes two bounded public reads at build time for up to 100 open PRs and five verify.yml runs for this SHA. Only numbers, draft states, run IDs, results and observation time survive. A concurrent workflow may still be running. Unavailable or rate-limited reads leave null. |

Campaign totals group each delta once by numbered Task or Omega series. Original batch links remain in ledger order, including batches integrated by another PR. No per-day rate, effort estimate or all-platform score is computed. Comparative audit trends need repeated measurements with identical flags. The portability ledger was the first such series, the native readiness ledger the second, the dependency-core ledger the third and the platform-foundations ledger the fourth. Full-system parity, a full data reconstruction denominator, review decisions, and research attribution require independent evidence.

## Publication and recovery

[Tracker CI](../.github/workflows/tracker.yml) validates PRs without media. The proposed-tracker artifact contains an offline preview. The tracker-layout artifact contains separate test images. Only a clean main push or manual main dispatch packages the public folder. Only the deployment job has Pages and OIDC write permissions. It checks the current main SHA again before deploying.

In **Settings → Pages → Build and deployment**, select **GitHub Actions** as the source. After review and merge, check the publish job's output URL. If Pages was enabled later, run **Absolute Zero tracker** manually on main. A failed build never replaces the previous snapshot. Correct the canonical input or generator in a PR. A missing optional evidence group appears as unavailable. Keep the exact matching and private-media gates independent of tracker CI.

## Temple execution

Generator 1.8 adds the separate campaign panel, now measured with `campaign-v2`. From a clean, committed
tree with the local image and lift dependencies, run

```sh
python3 tools/temple_execution.py "$ROM" --campaign > build-campaign.json &&
mv build-campaign.json tracker/records/campaign-execution.json
```

It applies the three-run method below to the continuous 37,376-step
reference route with isolated sound randomness. All three traces must
also match the independent Sigma VI digest through Prison entry.
Overlay instruction and call counts use both the loaded bank and PC,
including for overlapping addresses. Bound functions are eligible across
all banks, including unvisited ones. The stage builds its original draw
queues. Host GPU work, PCM output, real device timing and live progression
are separate checks. Keep the shorter historical Temple receipt.

Generator 1.6 adds the optional `temple_execution` snapshot. The receipt in
`tracker/records/temple-execution.json` describes one measured revision.
For a repeat, run the following from a clean checkout of the target revision
with Python 3.11+, a Linux C compiler and the probe available. Keep the image private.

```sh
python3 tools/temple_execution.py "$ROM" > build-temple.json &&
mv build-temple.json tracker/records/temple-execution.json
```

Refresh after changes to the Temple bridge, lifter, simulation, tape or interpreter.
The script needs `pycparser` (`byward/lift/requirements.txt`) for method `temple-v2`.
Review the receipt and run the tracker checks. An older revision may lack the
probe. Run the script by absolute path from the target checkout in that case.

Method `temple-v1` compiles temporary instrumented copies and checks that
startup and the full default Sigma V route with audio commands enabled yield
identical per-step stage and fighter samples with the bridge on and off.
The comparison covers the fields printed by absolute-zero/tests/stage.c. It cannot
establish equivalence of unsampled state. Rendering, mixing, other host services
and work outside the simulation loop are excluded. No benchmark of speed is implied.

Count each interpreter instruction fetch including delay slots and NOPs. Compare
the reduction against the bridge-off count. For the hybrid run count successful
bridge dispatches and interpreter fetches at exact matched starts in the global
and Temple banks. A loop can revisit a start. Internal C calls are invisible.
Distinct functions count the union of these two sets. The ranked list sums all
fetches inside matched half-open ranges and uses all hybrid fetches as denominator.
The campaign method above extends attribution to all banks.

Generator 1.7 accepts method `temple-v2` (Prometheus I). The hybrid run binds
the hand bridge and every [lifted recovered C](../byward/lift/README.md)
function, the control run neither, and a third run with
`BYWARD_LIFT_VERIFY=1` reruns each lifted call that enters from the
interpreter on the original instructions. All three must print identical
samples and the third must report no difference. `lifted_available` counts
functions in the generated table, `lifted_live` those bound in Temple,
`lifted_functions` those executed natively at least once and `lifted_calls`
all native entries, including calls between lifted functions, so the
matched-calls bar mixes entries from the interpreter with internal C calls.
`lifted_compared` counts compared calls. Interpreter fetches are counted
exactly as in `temple-v1`, so `baseline`, `interpreted` and the ranking stay
comparable across both methods. `--detail FILE` writes every executed matched
function with its remaining fetches, native calls and lift result.

Generator 1.10 accepts `temple-v4` and `campaign-v3` (Prometheus III). The
native run also gives every guest thread a host stack and binds the
[C equivalents](../absolute-zero/lift/assembly.tsv) of hand-written assembly. The
control run has neither and interprets the original context switches.
`lifted_switched` counts compared calls that reached a thread switch. Two
runs cannot share a switch, so the attempt is undone and the call runs once.
Its callees are still compared one by one, and `absolute-zero/tests/lockstep.c`
compares the whole memory of two machines. `assembly_functions` and
`assembly_calls` stay out of the lifted counts. `unrecovered` ranks what is
still interpreted outside matching C, as address ranges. `exact_functions`
counts the functions that ran natively with an
[exact layout](../byward/lift/README.md#exact-layouts). A run that reaches code
which no layout covers is refused. Fetches are counted as before, so `baseline`
and `interpreted` stay comparable.

The methods of Prometheus II, `temple-v3` and `campaign-v2`, also reported a
fast mode that took recorded values. It no longer exists, and neither do
records with it.
