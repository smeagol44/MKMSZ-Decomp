# Absolute Zero

An assembly-first reconstruction of **Mortal Kombat Mythologies: Sub-Zero** for Nintendo 64, USA Rev. 0. The baseline is the original game. Supply your own clean, big-endian ROM.

[**Latest official release**](https://github.com/smeagol44/MKMSZ-Decomp/releases/latest)  · [Release history](https://github.com/smeagol44/MKMSZ-Decomp/releases) · [**Interactive project tracker**](https://smeagol44.github.io/MKMSZ-Decomp/) · [Local preview and data definitions](tracker/README.md) · [PR maintenance](docs/tracker.md)

[![Matching C progress dashboard](docs/progress.svg)](docs/progress-history.tsv)

[![Byte-weighted function treemap](docs/progress-treemap.svg)](docs/progress-treemap.svg)

Green is verified matching C; blue-gray is catalogued SDK code and maintained assembly, startup included; amber is maintained C fallback; dark gray is unresolved or other mapped bytes, now only zeros. Block area represents bytes, not an estimated function count.

**2,374 of 2,374 maintained C functions match, covering 784,972 of 811,908 mapped CPU bytes (96.68%).** All three builds (assembly, mixed and external SDK) reproduce the original 16 MiB ROM. [Omega XVII](docs/campaigns/omega/17/omega17.md) leaves zero candidates in the current mapped-byte audit: 90 exact functions and 19,592 bytes. Outside matching C remain 24,272 bytes of identified external SDK code, 1,448 of maintained assembly and 1,216 of zeros, 12 of them unexplained. [Omega XVIII](docs/campaigns/omega/18/omega18.md) rebuilds the whole Nintendo library, all 24,272 of those bytes included, from external sources in one link. That is measured apart from matching C. Matching bytes do not establish how every function is used. [Sigma VIII](docs/campaigns/sigma/sigma8.md) gives 2,295 of the 2,374 functions a descriptive name and gathers the source by topic. [Omega XVI](docs/campaigns/omega/16/omega16.md) matches the last seven overlay functions, so every code byte of the eight stage overlays is exact C. [Sigma VII](docs/campaigns/sigma/sigma7.md) reviews the last 102 matching functions, so none is unclassified, and plays the original menus, saves and passwords in a lab. [Sigma VI](docs/campaigns/sigma/sigma6.md) carries the lab campaign on from Temple through the later stages and lists what a native port must share between them. [Sigma V](docs/campaigns/sigma/sigma5.md) plays the whole original Temple in a lab and records it as a reference for the native port. [Sigma IV](docs/campaigns/sigma/sigma4.md) adds the 3,228-byte floor contact routine and measures the original combat timing. [Omega XV](docs/campaigns/omega/15/omega15.md) recovers the seven functions that blocked the dependency core, including the animation interpreter and the strike test, and fourteen more: 21 exact functions and 30,464 bytes. [Sigma III](docs/campaigns/sigma/sigma3.md) completes Fire, the first stage overlay with every function matched, named and reviewed. [Omega XIV](docs/campaigns/omega/14/omega14.md) adds the 644-byte Ice Clone contact test. [Omega XIII](docs/campaigns/omega/13/omega13.md) adds 20 exact functions and 16,436 bytes across model, collision, effects and controller I/O. [Omega XII](docs/campaigns/omega/12/omega12.md) adds 30 exact functions and 32,320 bytes, including the [player dispatcher](docs/campaigns/omega/12/omega12-dispatch.md) and [target-specific allocation accesses](docs/campaigns/omega/12/omega12-low-access.md). [Omega XI](docs/campaigns/omega/11/omega11.md) adds 19 exact functions and 7,564 bytes, with a [BizHawk controller pool guide](docs/campaigns/omega/11/omega11-bizhawk.md). [Omega X](docs/campaigns/omega/10/omega10.md) adds 76 exact functions and 52,812 bytes. The [semantic ledger](docs/semantics.md) tracks understanding separately, following [Omega IX](docs/campaigns/omega/09/omega9.md). [Operation Sigma](docs/campaigns/sigma/sigma.md) classifies the whole resident enemy decision engine and the shared random generator. [Sigma II](docs/campaigns/sigma/sigma2.md) covers the character systems: player states, moves, specials, combos, reactions and throws. [Omega VIII](docs/campaigns/omega/08/omega8.md) builds on [Omega VII](docs/campaigns/omega/07/omega7.md), [Omega II](docs/campaigns/omega/02/omega2.md) and the [first campaign](docs/campaigns/omega/01/omega.md). [Task 8B](docs/campaigns/tasks/task8b/README.md) adds 42 exact functions and 64,740 bytes, including 33 larger than 1 KiB; its single-worker round 2 adds 5 Wind functions and 6,940 bytes. [Task 8A](docs/campaigns/tasks/task8a.md) adds 102 exact functions and 8,108 bytes. Task 8C and 8D work packages (batches 1 to 30) add 581 exact small and medium functions and 130,820 bytes, including 5 built with the per-unit GCC `-g` profile. [Task 10](docs/campaigns/tasks/task10-wind.md) adds 2,148 bytes in Wind and [seven switches](docs/campaigns/tasks/task10-switches.md) add 5,176 more. Two resident save routines with five switch tables add another 740 bytes. The total number of game functions remains unknown.

| Mixed build source | Bytes |
|---|---:|
| Matching C without fixed registers, excluding the SDK queue | 642,696 |
| Matching C with fixed registers | 142,240 |
| Local matching implementation of the SDK queue | 36 |
| Maintained startup, context, interrupt and 64-bit division assembly, including 20 bytes of alignment | 1,448 |
| Nonmatching C retained as generated assembly | 0 |
| Other locally generated MIPS assembly | 25,488 |
| Reconstructed file table, action pointers, graphics task data, switch and label vectors, library constants | 4,736 |
| Generated trailing FF fill | 1,086,624 |
| Binary passthrough, including boot, RSP, data and packages | 14,873,924 |
| Unclassified post-RSP gap passed through | 24 |
| **Total** | **16,777,216** |

All 25 pickup entries match. All maintained C functions match. The full ROM and external library sources stay local.

## Native application

**Absolute Zero** is the game as a standalone PC application for Linux,
Steam Deck and Windows, on its own engine, [Byward](byward/README.md). [Play](absolute-zero/RUN.md) a package from
[CI](absolute-zero/README.md#packages) or [build it](absolute-zero/README.md#build).
[Atlas II](docs/campaigns/atlas/atlas2.md) gave it its first-launch ROM
screen, main and pause menus and packages. [Aurora V](docs/campaigns/aurora/aurora5.md) runs continuous play with local
saves, and [Aurora VI](docs/campaigns/aurora/aurora6.md) adds true widescreen,
a sharper picture beside the original one, the story and the ending, and
settings for video, sound and controls. [Aurora VII](docs/campaigns/aurora/aurora7.md)
draws the game's words in full resolution. Beside the story there are a
[Randomizer](docs/campaigns/entropy/entropy1.md) and [Archipelago multiworlds](docs/archipelago.md) with
players of other games. The verified input route clears
Temple, Wind, Earth, Water and Fire and reaches Prison. Supply your own clean
USA Rev. 0 image once. The normal launcher installs the required game
resources locally. **Options** can rebuild them and optionally install
Trilogy. Make a player YAML under **Extras → Archipelago** and connect
under **Play → Archipelago**. See [Atlas V](docs/campaigns/atlas/atlas5.md)
for migration and private checks. No game media is included.

```sh
./absolute-zero
./absolute-zero --rom "/path/to/MKMSZ.z64" --continue
./absolute-zero --rom "/path/to/MKMSZ.z64" --campaign --verify
./absolute-zero --rom "/path/to/MKMSZ.z64" --tour --fps 0
```

The native application combines recovered C and an interpreter for the
remaining game code. It renders the scene and plays WESS audio locally.
The menus and `--continue` resume from the save made at a stage transition. Live sound shares
gameplay randomness, so the recorded route can diverge under live rules.
Prison through Fortress have entry checks here, and the ending runs to its
last credit. The owner reports a full
100% playthrough of Aurora V by Sagat, with every boss and stage. Recorded
late-stage routes, device measurements and pixel comparisons with a console
remain open.
See [controls and verification](absolute-zero/RUN.md). Use `--duel` for
[Aurora III](docs/campaigns/aurora/aurora3.md) or `--solo` for
[Aurora II](docs/campaigns/aurora/aurora2.md).

Night Signal (`--night-signal`) is the separate media-free
[Aurora I](docs/campaigns/aurora/aurora1.md) timing demo. The CMake build needs no game media or matching toolchain.
Press F1 for metrics, F2 to change the presentation
cap and F3 to switch interpolation. [Delta VIII](docs/campaigns/delta/delta8.md)
measures how much of the recovered C compiles, links and is verified on a
host, and proposes the next native steps. [Delta IX](docs/campaigns/delta/delta9.md)
breaks its dependency core down into game code, all recovered since Omega XV,
and the platform work a host can do now. [Delta X](docs/campaigns/delta/delta10.md)
builds that platform work: six of the eleven host ABIs it measured compile the
whole tree with the target's record sizes and offsets, and a tested
compatibility layer runs on x86, x86-64 and WebAssembly. [Delta XII](docs/campaigns/delta/delta12.md)
runs a frame from the game's own display-list code on the original microcode
and compares RT64 and libultraship against it, with recommendations for Aurora IV.

## Build

[Selectable targets and required inputs](docs/targets.md) cover the N64
matching build and PS1 research. Plain `make` still runs N64 verification.

Use Linux x86-64 with Python 3.11 or newer. Tested with Python 3.12. Debian/Ubuntu setup follows.

```sh
sudo apt-get install make gcc g++ python3-venv curl binutils-mips-linux-gnu qemu-user
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements-research.txt
make setup
make test
make verify ROM=/absolute/path/to/MKMSZ.z64
```

The base build only needs `requirements.txt`. The research set adds the test and PS1 dependencies. `make setup` downloads digest-checked Linux compiler tools into the ignored `.toolchain/` directory. The GCC compiler is a static i386 executable. The build falls back to qemu-i386 on hosts without native support. GNU MIPS binutils must be on PATH. Override `CROSS`, `MK_GCC` (directory with cc1 and as) or `IDO` (path to cc) if needed.

By default the input is `baserom.z64`. Keep originals outside `build/`, preferably outside this checkout. The expected SHA-256 is `9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.

| Command | Purpose |
|---|---|
| `make asm` | Generate assembly, assemble and link all nine CPU ranges plus startup, and produce `build/asm.z64` |
| `make mixed` | Relocate and compare the C functions, then substitute only exact matches in `build/mixed.z64` |
| `make verify` | Run both builds, audit progress, compare each output with the input and print SHA-256 |
| `make matrix` | Compare O1, O2 and O3 using the assigned compilers |
| `make test` | Exercise synthetic and compiled-code regression tests without a ROM |
| `make census` | Regenerate the scoped entry, ownership, flow, switch, pickup and queue reports |
| `make audit` | Run verify, check census drift, contiguous groups and N64 behavior (emulation requires owner authorization) |
| `make traces` | Add PS1 comparisons to audit. Requires owner authorization and the unpacked-files ZIP in PS1 |
| `make batch M2C=../m2c` | Evaluate the frozen Task 2 queue and rank remaining trials against the current census |
| `make benchmark M2C=../m2c` | Run the baseline and additional trials with development and held-out results |
| `make scale M2C=../m2c JOBS=4` | Search the frozen 2,172 extents with the current source context and local cache |
| `make scale-live M2C=../m2c` | Recompute the census and search current candidates, including weaker leads |
| `make rtl` | Capture GCC pass dumps and check all 16 Amulet binding combinations |
| `make coverage` | Reconcile byte ownership, subsystem totals, indirect calls and outside-window leads |
| `make sdk-exact ULTRA=../ultralib` | Repeat the older per-file SDK check and the PFS source experiment |
| `make sdk-source ULTRA=../ultralib` | Fetch the external SDK sources at the pinned commit, outside this repository |
| `make sdk-library ULTRA=../ultralib` | Link the Nintendo library alone, compare every byte and test each revision edit |
| `make verify-sdk ULTRA=../ultralib` | Build a third ROM whose whole Nintendo library comes from external sources |
| `make replay8a M2C=../m2c` | Replay Task 8A from the PR #9 context and compare all 187 decisions |
| `make unlinked M2C=../m2c` | Diagnose stack and switch recovery in the frozen 144 unlinked cases |
| `make review` | Review the original 629 exact drafts against the current source manifest and stock ROM |
| `make review-drafts BASELINE=../task5/build/scale` | Also verify local draft files and screen inferred signatures |
| `make large BASELINE=../task5/build/scale` | Replay the frozen large-function trials and paired GCC phase reports |
| `make large-live` | Regenerate the live queue, search it and try additional large-function repairs |
| `make packages` | Decode flag-1 streams in memory and check their declared lengths |
| `make actor-pair PS1=/path/to/ps1.zip` | Compare the documented actor allocation pair statically |
| [Selected unit trials](docs/engineering/unit-trials.md) | Compare all peers, including grouped IDO and GCC data units, against stock and a prior report |
| `make divergence` | Recompile and align differing basic blocks, stack references and live registers |
| `make record-pairs` | Align stock pickup records and audit the Bridge launches using the PS1 ZIP |
| `make triage` | Refresh the review list from an existing compiler sweep |
| `make tune-manager PERMUTER=../decomp-permuter` | Compare pickup manager variants, frame sizes and word distances |
| `make clean` | Remove generated local output |

The builds share intermediate names. The latest invocation owns the generated assembly, CPU ELF, map and section binaries. Inspect `build/code.tsv`, `build/regions.tsv`, `build/functions-O2.json` and `build/mixed.json` for the measurements.

[Second-contact replay](docs/campaigns/omega/04/omega4.md) compares native synthetic pickup predictions with the original N64 manager. Run `make pickup-predict` without media or `make pickup-replay ROM=/path/to/clean.z64` for both sides.

[Pickup timing](docs/campaigns/omega/05/omega5.md) traces how animation bounds affect contact and reversal on N64 and PS1. Either private input can be tested independently.

## Contribute

[Current approach and team agreement](docs/current-approach.md) · [Engineering review and debt register](docs/engineering.md) · [Source ownership](docs/architecture.md) · [Documentation index](docs/README.md) · [Regression evidence](docs/campaigns/omega/03/omega3-validation.md)

After verified matching progress, regenerate the dashboard with `python3 tools/progress_dashboard.py`. To record a milestone, add `--record "Task N" --pr N` (use the actual PR number). Commit both generated SVGs and milestone history with the implementation. `--check` checks for stale artwork without a ROM. The chart uses mapped CPU bytes, not an estimate of all game code or completion time; external SDK source is excluded to keep milestones comparable.

- [Task 8B large-function and gameplay recovery](docs/campaigns/tasks/task8b/README.md)
- [Task 8A recovery, independent evidence and reproduction](docs/campaigns/tasks/task8a.md)
- [Task 7 results, draft rewriting and large functions](docs/campaigns/tasks/task7.md)
- [Task 6 results, source review and reproduction](docs/campaigns/tasks/task6.md)
- [Task 5 results, pipeline, SDK evidence and remaining work](docs/campaigns/tasks/task5.md)
- [Task 4 results, pickup manager and held-out benchmark](docs/campaigns/tasks/task4.md)
- [Task 3 results and compiler experiments](docs/campaigns/tasks/task3.md)
- [Full-system validation procedure](docs/research/runtime.md)
- [Task 2 evidence, reproduction and limitations](docs/campaigns/tasks/task2.md)
- [ROM map, evidence and toolchains](docs/engineering/reconstruction.md)
- [PS1 comparison, automated search and behavioral checks](docs/research/ports.md)
- [Research sources, pins and reuse decisions](docs/research/sources.md)
- [Next milestones and matching workflow](docs/roadmap.md)

Never commit a ROM, disc, extracted asset, generated disassembly, vendor compiler, Ghidra dump or generated host port. Work on a branch and submit a pull request. Keep the research repositories read-only. Names and C declarations here are working descriptions of observed behavior. Original symbols, signedness, parameter types and complete structures have not been recovered.
