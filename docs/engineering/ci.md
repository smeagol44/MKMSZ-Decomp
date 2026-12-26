# Continuous integration

Three workflows check every pull request against `main`. None of them reads a
ROM, an extracted asset or any other private media. [Delta XI](../campaigns/delta/delta11.md)
measured them and made them faster without removing a check.

| Workflow | When it runs | Jobs |
|---|---|---|
| [Verify without game files](../../.github/workflows/verify.yml) | every pull request revision; every push to `main`; Mondays at 05:23 UTC; by hand | `verify (toolchain)`, `verify (matching)`, `verify (other)`, `native-readiness`, `dependency-core`, `platform-foundations (abi)`, `(declarations)`, `(services)`, `platform-foundations`, `verify-result` |
| [Absolute Zero tracker](../../.github/workflows/tracker.yml) | every pull request revision; every push to `main` | `validate`; `publish` on `main` only |
| [Native checks](../../.github/workflows/native.yml) | pull requests that touch `byward/`, `absolute-zero/`, `src/n64/`, the configuration that the lifter reads or the Delta VI and VII tools | `byward`, three compiler contracts, `linux-appimage`, `steam-runtime` |

A new push to a pull request cancels that pull request's runs that are still
going. Runs on `main` are never cancelled, so every merge is verified. A branch
without a pull request is not checked; open a draft pull request, or start the
workflow by hand with **Run workflow**, which always measures afresh.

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
- `verify-result`: green only when every job above succeeded. It is the one
  stable name to require in branch protection.

## Reuse of an identical result

The whole-tree report jobs (`native-readiness`, `dependency-core` and the three
`platform-foundations` parts) depend only on the tracked files they read and on
the runner's toolchain. [tools/ci_inputs.py](../../tools/ci_inputs.py) hashes
both: the path, mode and Git object id of every tracked file except Markdown,
and the runner image version with the version of every compiler, linker,
Node.js, Python and installed Python package the jobs use. On a pull request a
job restores an earlier result only under that exact digest, checks the stored
files against the digest and file hashes recorded by the run that produced
them, prints that run's link and its summary, and uploads the same artifact.
Anything else measures again.

The rules that keep a reused result from hiding a regression:

1. **Only identical inputs.** Any change to a C file, header, tool, test,
   workflow, requirement, configuration file or the runner image measures again.
   A Markdown edit is the only change that keeps the digest.
2. **The exclusion is proved on every measurement.** `ci_inputs.py run` executes
   the tool under a Python audit hook. If the tool opens a tracked Markdown
   file, or passes one to a subprocess, the job fails and asks for the
   exclusion to be removed.
3. **Only successful, audited measurements are stored.** A failed or cancelled
   measurement stores nothing.
4. **Only pull requests reuse.** Pushes to `main`, the weekly run and runs
   started by hand always measure and then store their results. GitHub limits a
   pull request to its own stored results and those of `main`, so one pull
   request never sees another's.
5. **The unit tests never reuse.** The unit tests read Markdown (the link check and
   the tracker tests), so they run on every revision.

A typical case: a review correction to a report on a pull request whose code
already passed. The report jobs reuse their results in seconds, while `verify`
and the tracker run in full.

## Measured times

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
4. Keep the default Actions cache limit (10 GB). A stored result is a few
   hundred kilobytes; unused ones expire after seven days.
