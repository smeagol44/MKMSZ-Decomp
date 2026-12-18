# Selecting a build or research task

Run from the repository root. Select a make goal explicitly. No target
discovers media or downloads it. Keep the originals outside the checkout.
Use a separate working tree for concurrent jobs. The existing build
directory contains shared scratch files and `make clean` removes it.

| Goal | Inputs and result |
|---|---|
| `make` or `make n64` | [N64 setup](../README.md#build) and `ROM`. Builds and compares assembly and mixed ROMs. |
| `make n64-check` | Also supply `ULTRA` for the external SDK. Checks census, dashboard, all three images, identical mixed/external reports and matching digests. |
| `make ps1` | [PS1 setup](../ps1/README.md). Set `PS1` to the unpacked-files ZIP. Reassembles and checks the boot EXE. No N64 files needed. |
| `make ps1-track` | Also set `BIN`, `CUE` and `MYTH`. Re-encodes the supplied sectors with the rebuilt EXE. Preserves the original filesystem. |
| `make ps1-test` | Synthetic analysis and correspondence tests. No media required. |
| `make ps1-prepare` | Validate and extract the nine analysis scopes to `PS1_WORK` from supported local media. |
| `make ps1-analyze PS1_SCOPE=bridge` | Run the configured [headless analyzer](../ps1/ghidra/README.md) on a prepared scope. Defaults to resident. Existing projects are protected. |
| `make ps1-panel` | Requires both media, `MYTH` and Git history through 69bf2a5. Replays [the historical panel](../ps1/README.md#cross-platform-panel) including bounded emulation. |
| `make pc` | Reserved. Returns failure without producing an artifact. |

`PS1_PYTHON` selects a Python executable, defaulting to `PYTHON`. Use
the appropriate environment for each goal. Set `PS1_WORK` to the same
private absolute directory outside the checkout for preparation, analysis
and queries to survive cleaning. The default is `build/ps1/ghidra`.
Direct Python commands and legacy make goals remain available.

For comparisons across revisions copy the earlier verified
`build/functions-O2.json` outside the checkout and pass its absolute path
as `PREVIOUS` to `make n64-check`. Without it the final comparison uses
the same-run mixed snapshot. A zero delta in this mode checks within-run
consistency only. Use `make test` separately for the media-free regression
suite. See [the reproduction protocol](omega2.md#checks).
