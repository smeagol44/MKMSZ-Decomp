# Selecting a build or research task

For repeated edits use [targeted checks](engineering/iteration.md).
Run from the repository root. Select a make goal explicitly. No target
discovers media or downloads it. Keep the originals outside the checkout.
Use a separate working tree for concurrent jobs. The existing build
directory contains shared scratch files and `make clean` removes it.

| Goal | Inputs and result |
|---|---|
| `make` or `make n64` | [N64 setup](../README.md#build) and `ROM`. Builds and compares assembly and mixed ROMs. |
| `make n64-check` | Also supply `ULTRA` for the external SDK. Checks census, dashboard, all three images, identical mixed/external reports and matching digests. |
| `make sdk-source` | Clones the pinned [external SDK sources](campaigns/omega/18/omega18.md#reproduce) to `ULTRA`. Needs network access and an unused path. |
| `make sdk-library` | `ROM` and `ULTRA`. Links the Nintendo library alone, compares every byte and shows that each revision edit is needed. |
| `make ps1` | [PS1 setup](../ps1/README.md). Set `PS1` to the unpacked-files ZIP. Reassembles and checks the boot EXE. No N64 files needed. |
| `make ps1-track` | Also set `BIN`, `CUE` and `MYTH`. Re-encodes the supplied sectors with the rebuilt EXE. Preserves the original filesystem. |
| `make ps1-test` | Synthetic analysis and correspondence tests. No media required. |
| `make ps1-prepare` | Validate and extract the nine analysis scopes to `PS1_WORK` from supported local media. |
| `make ps1-analyze PS1_SCOPE=bridge` | Run the configured [headless analyzer](../ps1/ghidra/README.md) on a prepared scope. Defaults to resident. Existing projects are protected. |
| `make ps1-panel` | Requires both media, `MYTH` and Git history through 69bf2a5. Replays [the historical panel](../ps1/README.md#cross-platform-panel) including bounded emulation. |
| `cmake -S absolute-zero -B build/absolute-zero/local` | Configure the [PC application](../absolute-zero/README.md) with its engine. Build with `cmake --build build/absolute-zero/local --config Release` and test with `ctest --test-dir build/absolute-zero/local -C Release`. No game files needed. |
| `cmake -S byward -B build/byward` | The same for [Byward Engine](../byward/README.md) alone. |
| `make pc` | Prints a pointer to the CMake projects above. |

`PS1_PYTHON` selects a Python executable, defaulting to `PYTHON`. Use
the appropriate environment for each goal. Set `PS1_WORK` to the same
private absolute directory outside the checkout for preparation, analysis
and queries to survive cleaning. The default is `build/ps1/ghidra`.
Direct Python commands and legacy make goals remain available.

The N64 recipes pass the existing `JOBS` setting (default 4) to each
C compile and link phase. Use `make n64-check JOBS=1` with the same media
and SDK arguments for serial reproduction, or lower the count on smaller
hosts. Direct invocations of `tools/build.py` are serial unless given
`--jobs N`. Without fork support the existing worker implementation stays
serial. Top-level recipes still run in order. Never launch concurrent
builds in the same checkout. Both mixed and external passes recompile,
relink and check the vector data independently.

For comparisons across revisions copy the earlier verified
`build/functions-O2.json` outside the checkout and pass its absolute path
as `PREVIOUS` to `make n64-check`. Without it the final comparison uses
the same-run mixed snapshot. A zero delta in this mode checks within-run
consistency only. GitHub Verify runs the media-free regression suite; use `make test` locally
for an affected failure or investigation, not as a duplicate of successful CI.
See [the reproduction protocol](campaigns/omega/02/omega2.md#checks).

## Retained reports and Omega VI

`make n64-inputs` runs the input checks for `n64-check` without compiling.
It verifies the stock ROM digest and rejects ROM and baseline paths
under `build/` or aliases anywhere in the existing output tree. It checks
file identity across hard links and symlinks, including linked directories.
Broken links and unreadable entries stop the check. Use a private output
directory and avoid concurrent writers. This preflight cannot protect
against links created after the scan. A supplied report must preserve the
current manifest prefix and its exact digests. Later additions are allowed.
It detects changed scopes, lengths, compiler assignments and digests
before compilation. It cannot establish that the saved
prefix is complete without an independent record of the starting point.
A prior unit key can advance only through a [reviewed migration](architecture.md#add-or-move-an-n64-unit)
with the same scoped start and linked digest. New reports keep the actual
current keys. Use identical inputs for the two within-tree comparisons.

For a comparison against merged Omega V, retain an unmodified copy of
`build/functions-O2.json` from the verified c4710c7 checkout. Both builds
there gave SHA-256
`9c7ffbee566b8593a80bc1b30bc5e61f6341c40b648df5df122d0ba165f35974`.
Use that file's absolute path below.

```sh
make n64-check OMEGA6=1 PREVIOUS="$SAVED" ROM="$ROM" ULTRA="$ULTRA"
```

The optional mode pins that full file before any recipe writes output and
checks it again when computing gains. Even a valid shorter prefix fails.
Other milestones can still use the historical `PREVIOUS` workflow.
For existing outputs the comparison alone is
`python3 tools/verify_growth.py "$SAVED" --omega6`. It verifies the three
image hashes and current report, but cannot prove when they were built.
Use the full make goal for independent mixed and external builds.
Work-package receipts now check the digest manifest and require a fresh,
identical second report whenever `--ultra` is supplied. Keep the receipt
output separate from the input ROM.
