# Continuous integration

See [the iteration guide](iteration.md) for local checks and [Atlas VI](../campaigns/atlas/atlas6.md)
for current measurements. [Atlas VII](verification.md) sets the scope of
necessary evidence; CI handles routine automated suites without requiring
developers or reviewers to duplicate them. Every workflow uses a checkout
without private media. Verify and the tracker run on every PR targeting main.

| Workflow | When it runs | Jobs |
|---|---|---|
| [Verify without game files](../../.github/workflows/verify.yml) | every pull request revision; every push to `main`; Mondays at 05:23 UTC; by hand | `verify (toolchain)`, `verify (matching)`, `verify (other)`, `native-readiness`, `dependency-core`, `platform-foundations (abi)`, `(declarations)`, `(services)`, `platform-foundations`, `verify-result` |
| [Absolute Zero tracker](../../.github/workflows/tracker.yml) | every pull request revision; every push to `main` | `validate`; `publish` on `main` only |
| [Native checks](../../.github/workflows/native.yml) | pull requests that touch `byward/`, `absolute-zero/`, `src/n64/`, the configuration that the lifter reads or the Delta VI and VII tools | `byward`, three compiler contracts, `linux-appimage`, `steam-runtime` |
| [Archipelago](../../.github/workflows/archipelago.yml) | client, world, shared build and workflow paths | `multiworlds`, `windows-certificates` |
| [Release](../releases.md) | release paths on a PR or explicit dispatch | plan, Verify, Native checks, Archipelago, assembly and owner-authorized publication only |

A new push to a pull request cancels its superseded ordinary runs. Main
runs are never cancelled. Open a draft PR for CI feedback and continue other
nonoverlapping work while checks run. Do not wait on every draft checkpoint
or independently repeat passed jobs. Use the final candidate's workflow
summary, inspect failures or suspicious evidence, and use the existing
manual dispatch to cover a relevant workflow not triggered by its paths.
Standalone native README edits do not trigger Native checks; isolated chime,
decor and typeface implementation edits use Native CI instead of the AP
real-server matrix; the full release
workflow still calls every suite. Workflow scope is not a pass or a waiver
of a relevant check. A read-only release rehearsal that covers the same
candidate and jobs is sufficient evidence for those jobs, not a reason to
repeat them manually; it cannot excuse a real failure.

## What each job checks

- `verify (toolchain)`, `verify (matching)`, `verify (other)`: `make setup`, then the unit tests of
  `make test` on three runners. [tools/ci_tests.py](../../tools/ci_tests.py)
  partitions exactly the tests `make test` discovers, split into `tests/toolchain`, `tests/matching` and
  every other test, including any new package and any module that fails to
  import. The toolchain shard includes the compile and link of all exact
  matches against `config/matches.sha256` (`test_c_relocations`), which runs in
  four worker processes and compares every function's digest as before.
- `native-readiness`, `dependency-core`: the Delta VIII and IX whole-tree
  reports with their ledger rows (`--row`).
- `platform-foundations (abi)`, `(declarations)`, `(services)`: the three
  independent shares of `platform_foundations.py --all`, measured on separate
  runners. `platform-foundations` joins them with `--combine` into the same
  JSON, summary, ledger row and pass or fail as `--all`, and fails when the
  ledger row is withheld. Locally, `--all` still measures everything in one
  command.
- `byward` checks [the boundaries](../architecture.md#the-three-parts), then builds and
  tests a copy of the engine's folder outside the repository.
- The three compiler contracts install `pycparser` and configure with
  `-DBYWARD_LIFT=ON`, so the [lifted recovered C](../../byward/lift/README.md)
  and its `byward_lift` test build with GCC, Clang and ClangCL. The SDK image of
  `steam-runtime` has too old a Python, so the job generates `lifted.c` on the
  runner and passes it as `BYWARD_LIFT_SOURCE`.
- `verify-result` covers every Verify job, including all three unit-test shards. It is the one
  stable name to require in branch protection.

## Reuse of an identical result

Only the five console report jobs can reuse a measurement. These are
`native-readiness`, `dependency-core` and the three `platform-foundations`
parts. They compile and analyze the historical console tree. They have
no dependency on the game application or the engine.

- These five jobs use a non-cone sparse checkout that physically omits
  `absolute-zero/` and `byward/`. [ci_inputs.py](../../tools/ci_inputs.py)
  refuses `--isolated` if either path exists, including a symlink. The default
  full-tree mode has a separate digest. Restore the full checkout and remove
  both `--isolated` options before adding a native dependency to a report.
- The key includes job, schema, isolation mode, paths, modes and blob IDs of
  all other tracked files except Markdown, the runner image and probes of
  the compilers, linkers, Node.js, Python and installed Python packages.
  The dependency report fixes Python's hash seed so ties in its reference
  counts have a repeatable order.
- Each fresh run still audits tracked excluded files opened by Python or
  passed as subprocess arguments. A violation fails the job. The workflow
  saves a result only on success. On an exact hit it checks provenance,
  report JSON and file hashes, prints the producing run and reuploads the
  evidence. Missing or damaged results are measured again. The platform
  join checks the parts on every run.
- Only ordinary PRs may reuse results. Main, scheduled, manual and release
  calls (including rehearsals) always measure again. Unit tests, native
  tests and tracker validation never reuse test outcomes. Their checkouts
  remain complete.

## Build inputs and test scheduling

The [native cache action](../../.github/actions/native-cache/action.yml)
keeps downloaded archives outside build trees. Each configuration extracts
its own dependencies through the original CMake URL and SHA-256 checks.
The archive key includes OS, profile and dependency declarations. Old keys
can supply downloads for revalidation. Python setup caches downloads, then
runs the existing installs. No installed virtual environment is restored.

Linux jobs use a hash-pinned ccache executable, with a 128 MB limit per
profile. A runner image, SDK digest where applicable, architecture and
profile separate stores. Source hashes choose a snapshot. On a prefix hit,
ccache itself still checks the compiler contents, options and preprocessed
input for every object. Direct mode is off. Unsupported precompiled-header
work runs normally. The job log ends with cache statistics. Manual and
release builds use lookup-only mode so no compiler cache is downloaded.
Windows retains Visual Studio and ClangCL and shares only downloads.
Never cache a build directory, AST pickle, package, game file, profile,
test output or private data in these caches.

CTest runs all registrations with four workers. The longer shell test
starts early. Its existing private working folder and each other test's
separate outputs keep the runs independent. Give any new tests that share
a mutable resource their own directories or use a CTest resource lock.
Window, pacing, audio, sanitizer, package, real server and certificate
checks keep their separate commands and pass criteria. Steam pulls its two
pinned SDKs during lifting and compilation, checking completion before use.

## Historical Delta XI times


Wall time from the start of a pull request run to its last job, on GitHub's
`ubuntu-24.04` runners. Before: Delta X's last revision
([#175](https://github.com/smeagol44/MKMSZ-Decomp/pull/175), run 51092990475).
After: the final workflow on Delta XI's pull request
([#177](https://github.com/smeagol44/MKMSZ-Decomp/pull/177)), run 51122296187 for
a code change and run 51123225843 for a Markdown-only change.

| | Before | After, code changed | After, Markdown only |
|---|---|---|---|
| Runs per pushed revision | 2 (push and pull request) | 1 | 1 |
| Whole run | 14 min 20 s (push copy 17 min 52 s) | 3 min 25 s | 2 min 35 s |
| Unit tests | 4 min 34 s | 2 min 42 s, two shards | 2 min 23 s, two shards |
| `native-readiness` | 2 min 48 s | 1 min 31 s | reused, 15 s |
| `dependency-core` | 4 min 47 s | 2 min 51 s | reused, 27 s |
| `platform-foundations` | 14 min 17 s | 3 min 1 s slowest part, then an 11 s join | reused parts, 21 to 56 s, then a 13 s join |

Run-to-run variation on GitHub's runners is large: the same `abi` measurement
took 2 min 13 s in one run and 4 min 21 s in a later one. Every run is listed in
[Delta XI](../campaigns/delta/delta11.md#measurements).

## Running the checks locally

```sh
make test                                   # what the three verify shards run, after make setup
python3 tools/native_readiness.py --row
python3 tools/dependency_core.py --row
python3 tools/platform_foundations.py --all --row        # about 6 minutes on four cores
python3 tools/platform_foundations.py --part abi         # one share, as CI runs it
python3 tools/platform_foundations.py --combine build/platform-foundations-{abi,declarations,services}.json --row
```

## Recommended repository settings

`main` has no branch protection today, so no check is formally required. These
settings would enforce the existing review practice; they are the owner's to
change.

1. Protect `main` and require the status checks `verify-result` and `validate`.
   `verify-result` covers every verify job, including each platform-foundations
   part. Do not require the Aurora checks: they run only when native paths
   change, and a required check that never starts blocks the merge.
2. Leave "Require branches to be up to date before merging" off. With it, every
   merge to `main` makes each open pull request rebase and run again. The push
   run on `main` checks the merged tree in any case.
3. Turn on "Automatically delete head branches", so merged branches do not
   accumulate.
4. Monitor cache size and eviction in Actions. A missing cache must always
   be recoverable from the pinned upstream inputs and a fresh measurement.
