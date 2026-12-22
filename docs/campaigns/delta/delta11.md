# Operation Delta XI · CI acceleration

A pull request waited 14 to 18 minutes for its checks, and a one-line review
correction waited as long again. This campaign measured where that time went
and removed it without removing a check. Every report the CI produces holds
the same data as before. The base is
merged `main` at `65d7c49` (Delta X,
[#175](https://github.com/smeagol44/MKMSZ-Decomp/pull/175)), which includes
Aurora III ([#174](https://github.com/smeagol44/MKMSZ-Decomp/pull/174)) and
Omega XV ([#176](https://github.com/smeagol44/MKMSZ-Decomp/pull/176)). No file
under `src/`, `config/`, `asm/`, `native/` or `ps1/` changes, and no function,
byte, manifest row, layout or ROM build input changes. The ROM builds keep their
serial compile path. How the workflows run now is in
[the CI reference](../../engineering/ci.md).

## Result

1. **A pull request revision is checked in about 3 to 5 minutes instead of 14
   to 18.** Delta X's last revision took 14 min 20 s. With the final workflow a
   code revision of Delta XI took 3 min 25 s (§[Measurements](#measurements)).
2. **A Markdown-only revision reuses the report results** when the rest of the
   tree is unchanged, so only the unit tests and the tracker run in full. The
   measured one took 2 min 35 s.
3. **Each pushed revision runs once.** `verify.yml` ran on the push and again
   on the pull request; 88 duplicate push runs were recorded in the 19 hours
   before this campaign. Superseded pull request runs are now cancelled.
4. **Runner time per revision fell from about 59 to about 18 minutes**, so
   parallel pull requests queue less.

## Where the time went

| Job (Delta X, last revision) | Time | Cause |
|---|---|---|
| `platform-foundations` | 14 min 17 s | One serial pass of five measurements. The full-tree links read the symbols of all 1,251 objects one `llvm-nm` call at a time, twice per ABI (about 200 s); the dependency graph was measured twice, the second only to group the services the first already listed (about 65 s). |
| `verify` | 4 min 34 s | `test_c_relocations` compiles and links all 2,276 matches serially (146 s). |
| `dependency-core` | 4 min 47 s | Symbol tables of every object read one at a time after the parallel compile. |
| `native-readiness` | 2 min 48 s | The same pattern. |
| whole workflow, push copy | 17 min 52 s | The same jobs again for the push event. |

A main run on 22 December (`51089604001`) was also cancelled after 12 minutes
because `apt-get` stalled on a mirror.

## Changes

- **Triggers and concurrency.** `verify.yml` runs on pull requests, pushes to
  `main`, weekly and by hand. A newer push cancels its pull request's running
  checks, in `verify.yml` and `tracker.yml`. Runs on `main` are never cancelled.
- **Package installs.** [tools/ci_apt.sh](../../../tools/ci_apt.sh) installs the
  same packages with network timeouts and three attempts, and keeps the
  downloaded files per runner image; apt still reads fresh package lists and
  checks each kept file against them. `pip` downloads are cached by
  `setup-python`.
- **Parallel reads.** `host_abi.link_abi` reads the symbol and WebAssembly
  kind tables of its objects in parallel. `native_readiness` and
  `dependency_core` read each object's symbols in the compile worker.
  `platform_foundations.build` compiles its objects in parallel. The layout
  probe runs its eleven ABI probes of one header together. Results keep input
  order and insertion order, so every report is unchanged.
- **One dependency graph.** `dependency_core.measure` accepts the service
  groups as a function of the keys the layer leaves, so
  `platform_foundations` measures the graph once.
- **Three parts.** `platform_foundations.py --part abi|declarations|services`
  measures one share; `--combine` joins the three into the result, summary,
  ledger row and exit status of `--all`. CI runs the parts on three runners.
- **Parallel test compile.** `native.compile_all(jobs=N)` compiles the units,
  then links the functions, in `N` forked processes, and yields them in the
  serial order. Every file a unit or function writes carries its own name, the
  two phases do not overlap, and IDO linked starts return with the code. Only
  `test_c_relocations` uses it; the ROM builds keep `jobs=1`.
- **Reuse of identical results.** [tools/ci_inputs.py](../../../tools/ci_inputs.py)
  computes each report job's input digest and audits every fresh measurement
  ([rules](../../engineering/ci.md#reuse-of-an-identical-result)).
  [tests/host/test_ci_inputs.py](../../../tests/host/test_ci_inputs.py) covers
  the digest, the reuse check and the audit.
- **Two test shards.** [tools/ci_tests.py](../../../tools/ci_tests.py) runs the
  tests of `make test` as two shards on two runners: `tests/toolchain`, and
  every other test, with new packages and failed imports in the second.
  [tests/reporting/test_ci_tests.py](../../../tests/reporting/test_ci_tests.py)
  checks that the shards cover every discovered test once. `make test` stays
  the local command.
- **One required check.** `verify-result` is green only when every verify job
  succeeded.
- **No duplicate tests.** The report jobs no longer rerun
  `test_dependency_core` and `test_platform_foundations`, which `make test`
  already runs in the verify shards.

## Measurements

GitHub `ubuntu-24.04` runners, wall time from a run's start to its last job.

| Run | Revision | Whole run | `verify` | `native-readiness` | `dependency-core` | `platform-foundations` |
|---|---|---|---|---|---|---|
| [51092990475](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51092990475) | #175 last revision, pull request | 14:20 | 4:34 | 2:48 | 4:47 | 14:17 |
| [51092976701](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51092976701) | the same revision, push copy | 17:52 | 7:12 | 3:57 | 3:33 | 17:48 |
| [51097898488](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51097898488) | `main` after #175 | 15:17 | 5:12 | 2:51 | 4:53 | 15:12 |
| [51113495152](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51113495152) | #177 first revision | 4:46 | 4:36 | 1:43 | 2:56 | 3:19 slowest part + 0:16 join |
| [51115077878](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51115077878) | #177, processes in the test compile | 3:54 | 3:43 | 2:17 | 2:04 | 3:01 slowest part + 0:13 join |
| [51116481412](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51116481412) | #177, Markdown only | 4:32 | 4:21, of which 1:50 a slow package download | 0:11 reused | 0:16 reused | 0:26 reused parts + 0:12 join |
| [51118036475](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51118036475) | #177, package cache added | 5:12 | 4:13 | 1:39 | 2:49 | 4:48 slowest part + 0:11 join |
| [51122296187](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51122296187) | #177, final workflow: tests in two shards | 3:25 | 2:04 and 2:42 | 1:31 | 2:51 | 3:01 slowest part + 0:11 join |
| [51123225843](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51123225843) | #177, final workflow, Markdown only | 2:35 | 2:09 and 2:23 | 0:15 reused | 0:27 reused | 0:56 slowest reused part + 0:13 join |

`test_c_relocations` took 146 s before, 134 s with threads (the link spends
most of its time in Python reading ELF files) and 62 s with four processes.
The same work can take twice as long on one GitHub runner as on another: the
`abi` measurement took 2 min 13 s in run 51115077878 and 4 min 21 s in run
51118036475. In
run 51116481412 a mirror delivered 12.7 MB of packages at 127 kB/s, which is
why downloaded packages are now kept per runner image.

Locally, on four cores (GCC 13.3, Clang 18.1, LLD 18, Node.js 22, Python 3.13):

| Measurement | Before | After |
|---|---|---|
| `platform_foundations.py --all` | 12 min 2 s | 6 min 10 s |
| parts `abi`, `declarations`, `services` | | 119 s, 127 s, 89 s |
| `native_readiness.py --row` | 89 s | 68 s |
| `dependency_core.py --row` | 122 s | 75 s |

## Verification

- `platform_foundations.py --all` before and after, and `--combine` of the
  three parts, give JSON that is identical as data, and the same ledger row
  (`units` 1,251, `exact_functions` 2,276, `abis` 11 and the rest).
- `native_readiness.py --row` gives identical JSON before and after.
- `dependency_core.py --row` gives identical JSON before and after with a fixed
  `PYTHONHASHSEED`. Without one, its eighth hub (a tie at six references) can
  differ between any two runs, before this campaign as well: the hubs are
  counted over a set, so ties follow string hash order. No ledger column uses
  the hubs. Fixing the order is left to the report's owner.
- The tests of `make test` pass in CI: 524, the 511 of Delta X and 13 new ones,
  85 in the toolchain shard and 439 in the other, with the same two skips as
  before (MinGW is not installed; one fixture needs LLD, which the verify
  shards do not install). They include the compile and digest check of all
  2,276 matches in worker processes.
- Every fresh report measurement in CI ran under the audit and read no
  Markdown file.

## Limitations

- Reuse depends on GitHub's cache. A result can expire or be evicted; the job
  then measures, which is the safe direction.
- The digest records tool versions, not every system library. The runner image
  version stands for the rest, and the weekly run measures each new image.
- The Aurora workflow was not changed. It runs only on native paths and took
  about 3 minutes.

Tracker: no metric impact. No ledger row, milestone, counter or tracker input
changes.

## Restart point

Merged `main` after this campaign. To extend CI with another whole-tree report,
follow the template of the report jobs in `verify.yml`: add the job name to
`tools/ci_inputs.py`, run the tool through `ci_inputs.py run`, and store only
after a successful measurement.
