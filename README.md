# MKMSZ-Decomp

An assembly-first reconstruction of **Mortal Kombat Mythologies: Sub-Zero** for Nintendo 64, USA Rev. 0. The baseline is the original game. Supply your own clean, big-endian ROM.

Both the assembly build and the mixed C/assembly build reproduce the 16 MiB input exactly. **396 of 403 attempted C functions match, covering 46,700 of 811,908 mapped CPU bytes (5.7519%).** The [Task 5 audit](docs/task5.md) measures 46,672 matching bytes in 805,904 bytes of provisional static flow (5.7913%). All 25 pickup entries match, including one GCC register-constrained implementation. The total number of game functions remains unknown.

| Mixed build source | Bytes |
|---|---:|
| Matched, relocated C | 46,700 |
| Maintained startup and context assembly, including 20 bytes of alignment | 424 |
| MIPS assembly generated locally and reassembled | 764,784 |
| File table rebuilt from the manifest | 2,064 |
| Generated trailing FF fill | 1,086,624 |
| Binary passthrough, including boot, RSP, data and packages | 14,876,596 |
| Unclassified post-RSP gap passed through | 24 |
| **Total** | **16,777,216** |

The seven nonmatching C bodies describe 1,556 original bytes included in the generated assembly row. Most code is still generated from the input on each build. The table counts bytes by production method. Many package contents and data structures still need identification. Neither image is distributed.

## Build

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
| `make sdk-exact ULTRA=../ultralib` | Check unmasked SDK code and the PFS source experiment |
| `make divergence` | Recompile and align differing basic blocks, stack references and live registers |
| `make record-pairs` | Align stock pickup records and audit the Bridge launches using the PS1 ZIP |
| `make triage` | Refresh the review list from an existing compiler sweep |
| `make tune-manager PERMUTER=../decomp-permuter` | Compare pickup manager variants, frame sizes and word distances |
| `make clean` | Remove generated local output |

The two builds share intermediate names. The latest invocation owns the generated assembly, CPU ELF, map and section binaries. Inspect `build/code.tsv`, `build/regions.tsv`, `build/functions-O2.json` and `build/mixed.json` for the measurements.

## Contribute

- [Task 5 results, pipeline, SDK evidence and remaining work](docs/task5.md)
- [Task 4 results, pickup manager and held-out benchmark](docs/task4.md)
- [Task 3 results and compiler experiments](docs/task3.md)
- [Full-system validation procedure](docs/runtime.md)
- [Task 2 evidence, reproduction and limitations](docs/task2.md)
- [ROM map, evidence and toolchains](docs/reconstruction.md)
- [PS1 comparison, automated search and behavioral checks](docs/ports.md)
- [Research sources, pins and reuse decisions](docs/sources.md)
- [Next milestones and matching workflow](docs/roadmap.md)

Never commit a ROM, disc, extracted asset, generated disassembly, vendor compiler, Ghidra dump or generated host port. Work on a branch and submit a pull request. Keep the research repositories read-only. Names and C declarations here are working descriptions of observed behavior. Original symbols, signedness, parameter types and complete structures have not been recovered.
