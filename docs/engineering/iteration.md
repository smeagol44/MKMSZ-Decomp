# Build once per configuration

Start at the repository root. Keep a build directory for each compiler,
SDK, build type and set of options in the same worktree. Use separate
worktrees for concurrent jobs that write to `build/`. Never reuse an
entire build tree from another path, branch workspace or machine.

## While editing

Install the [native prerequisites](../../absolute-zero/README.md#build) once.
On Linux, a typical core iteration is

```sh
python3 -m pip install -r byward/lift/requirements.txt
b=build/absolute-zero/core
cmake -S absolute-zero -B "$b" -G Ninja -DCMAKE_BUILD_TYPE=Release -DAZ_APP=OFF -DBYWARD_LIFT=ON
cmake --build "$b" --parallel 4 --target check-player
```

Repeat just the last line after editing. Ninja follows changed dependencies
and CMake reconfigures when necessary. Use the desktop configuration for
anything involving the application, SDL, menus, packages or networking.

```sh
b=build/absolute-zero/linux-gcc
cmake -S absolute-zero -B "$b" -G Ninja -DCMAKE_BUILD_TYPE=Release -DBYWARD_LIFT=ON
cmake --build "$b" --parallel 4 --target check-frontend check-player_files
```

Each `check-<name>` builds the test prerequisites and runs the exact
registered CTest with its normal arguments, directory and criteria. Use
one build command at a time in a given directory. List registrations with
`ctest --test-dir "$b" -C Release -N` and Ninja targets with
`ninja -C "$b" -t targets all`. For Visual Studio use the
[Windows preset](../../absolute-zero/README.md#build) and add
`--config Release` to the build. The shortcuts are optional. Any plain
`add_test` remains in integration and CI. If a test has no shortcut, build
the default targets first, then run the exact test with
`ctest --test-dir "$b" -C Release --no-tests=error --output-on-failure -R '^name$'`.
Reconfigure explicitly when changing SDKs, package availability, environment
or build options. A new compiler or a changed system dependency warrants a
fresh build directory.

| Work in progress | First feedback |
|---|---|
| Clock, lift generator, audio | `check-byward_clock`, `check-byward_lift`, `check-audio_numerics` |
| Practice and placement | `check-player`, `check-encounter`, `check-placements` |
| Campaign and characters | `check-bridge`, `check-queue`, `check-characters`, then relevant private probes |
| Menus and exports | `check-frontend`, `check-player_files`, then `check-shell` |
| CLI under investigation | `cmake --build "$b" --parallel 4 --target campaign_trace` builds that driver only |
| Verification tooling | `PYTHONPATH=tools python3 -m unittest discover -s tests -p 'test_ci*.py' -v` |
| Matching C | Use [unit trials](unit-trials.md) and compare every peer against retained evidence |

### Optional local caches

For a new Ninja build with ccache installed, set the following before
configuring. Keep the environment when building. Use directories owned
by you on the local machine. Give concurrent downloaders separate directories.

```sh
export CMAKE_C_COMPILER_LAUNCHER=ccache CMAKE_CXX_COMPILER_LAUNCHER=ccache
export CCACHE_COMPILERCHECK=content CCACHE_NODIRECT=1
export CCACHE_DIR="${XDG_CACHE_HOME:-$HOME/.cache}/absolute-zero/objects"
export BYWARD_DOWNLOAD_DIR="${XDG_CACHE_HOME:-$HOME/.cache}/absolute-zero/archives"
```

CMake remembers the launcher and download directory. Check the compiler's
work with `ccache -s` and Ninja's decisions with `ninja -C "$b" -d explain`.
Prefer an ordinary incremental build. Even a fully warm compiler cache
still pays for preprocessing and the lifter after a clean. Do not configure
a shared or remote cache for a private workspace. Never export parsed
trees, saves, traces, personal settings, game files or extracted data.

## Integration and final PR validation

1. After a coherent change, build the full affected configuration and run
   **every** registered test. For desktop work this includes the application.
   For engine changes also test the independent Byward build. Use bounded
   parallelism and reduce the worker count on smaller hosts. Keep timing
   and private runs isolated from load and one another.

   ```sh
   cmake --build "$b" --config Release --parallel 4
   ctest --test-dir "$b" -C Release --parallel 4 --no-tests=error --output-on-failure
   ```

2. Before review, run the [applicable checks](../../AGENTS.md), including
   affected package, replay, comparison and device procedures. For console
   work retain the [intake and three-image checks](../targets.md). Use
   the default four workers for `make n64-check` or `JOBS=1` for serial
   reproduction. Keep `make test`, tracker validation and specialist
   acceptance checks intact.
   `make setup` verifies retained compiler archives and extracts the tools
   again. The three [CI shards](ci.md) together run the suite. Running all
   three locally in addition to `make test` repeats the same tests.
3. Check CI for the actual PR revision and base. Follow [tracker policy](../tracker.md).
   Record which commands ran, skips, failures, inputs and run links. A
   targeted success is development feedback only. Recheck after integration
   or a rebase. Reuse a report only via the [audited CI path](ci.md#reuse-of-an-identical-result).
   Do not infer a pass from a path filter, a cached object or an older revision.
4. For [releases](../releases.md), Mark uses the exact pinned revision,
   complete workflows, package audits and read-only rehearsal. Only the
   owner's explicit release request permits publication.
