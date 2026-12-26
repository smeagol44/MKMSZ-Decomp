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

Follow [the verification policy](verification.md). Run the smallest meaningful
regression locally, including private tests CI cannot perform where relevant.
Push a coherent revision and let the applicable GitHub Actions suites run.
Continue independent work in another worktree while CI runs; don't watch its
logs or rerun a green job locally. Only inspect failed, unexpected or incomplete
results, or evidence needed to establish a new claim.

For debugging a broad native change, a complete local build and unfiltered CTest
remain available (`cmake --build "$b" --config Release --parallel 4` and
`ctest --test-dir "$b" -C Release --parallel 4 --no-tests=error --output-on-failure`).
These are not extra requirements when the same tests run in CI. Matching changes
still require the [three-image checks](../targets.md) and retained digest baseline.

Before merge, verify the final tested head/base or establish equivalent inputs
for any carried evidence. Record the relevant checks, their result and limits
once in the PR. Do not infer a pass from a path filter, a cached object or an
unrelated older revision. [Official releases](../releases.md) retain the full
pinned workflows and package audits and require the owner's explicit request.
