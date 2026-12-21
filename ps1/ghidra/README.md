# PS1 Task 2 — private Ghidra analysis workspace

This is analysis infrastructure, not a PS1 matching build or source reconstruction.
Use only locally supplied media. No game file, generated program database,
generated pseudocode, disassembly, external SDK archive, or analysis dump is
versioned. The original N64 build, matching counts and address space are untouched.

## Tool selection

| Component | Selected build | Rationale |
| --- | --- | --- |
| Ghidra | 12.1.2 PUBLIC (20260605) | Same release as MKMSZ-Ghidra's N64 baseline; official headless analyzer and decompiler. |
| PSX loader | lab313ru/ghidra_psx_ldr 2026.11.29, 12.1.2 artifact | Native PS-X EXE header, PSX little-endian MIPS language/GTE support, hardware map and PsyQ signatures. |
| PyGhidra | 3.1.0 from bundled wheel; JPype 1.5.2 | Native CPython API, inspect persisted Ghidra objects without exporting a project or keeping a server running. |
| Java | Full JDK 21 | Headless Ghidra **needs a JDK**, including javac; a Java runtime alone is insufficient. Tested with Temurin 21.0.13.1+2. |
| Python | 3.12.16 (3.11+ required) | Standard library input verification; PyGhidra isolated in a venv. |

The exact download URLs and SHA-256 pins are in [setup.sh](setup.sh).
Avoid mixing extension binaries for different Ghidra versions. Install in
`Ghidra/Extensions/`, not just the ZIP storage directory `Extensions/Ghidra/`.
Ghidra's headless switch takes the **class name** `PsxLoader`, not the displayed
loader description. The native PSX loader is preferable to a raw MIPS importer:
the latter needs a manual header, entry point, CPU/ABI, map and SDK setup. The
extension's PsyQ signatures and GTE-specific instructions are useful but do not
prove source-level types or compiler identity. Its GUI overlay manager is not
required here. Jython or Java scripts can drive headless Ghidra; Java is used for
the pre-analysis memory edit, and PyGhidra for JSON queries. An MCP/REA-style
bridge was not necessary; MythologyKombat's REA attempt could not open this PSX
EXE, while ordinary headless worked. No port framework or network service is
needed for analysis.

Sources:
- [Ghidra official release](https://github.com/NationalSecurityAgency/ghidra/releases/tag/Ghidra_12.1.2_build),
  [PyGhidra API (bundled README)](https://github.com/NationalSecurityAgency/ghidra/tree/Ghidra_12.1.2_build/Ghidra/Features/PyGhidra/pypkg).
- [PSX loader release](https://github.com/lab313ru/ghidra_psx_ldr/releases/tag/2026.11.29).
- [Task 1](../README.md), [PR #57](https://github.com/smeagol44/MKMSZ-Decomp/pull/57),
  [cross-platform panel](../panel.tsv), [existing evidence ledger](../../docs/research/sources.md)
  and [ports study](../../docs/research/ports.md).
- [MKMSZ-Ghidra](https://github.com/smeagol44/MKMSZ-Ghidra): verified N64
  metadata practices (digest guards, explicit scope, local databases, no
  inferred symbol transfer).
- [MythologyKombat pinned revision](https://github.com/PAumedes/MythologyKombat/tree/a7bda2c663ef870153a14c389b6d0b03aa59ae26):
  `docs/EXE_OVERLAYS.md`, `docs/SETUP.md`, `docs/SYMBOLS.md`, `game.toml`,
  `aot/overlays.json`, `seeds/ghidra_funcs.txt`, `symbols.toml`. Only factual
  map/identity records from the overlay manifest are reproduced; no third-party
  implementation or signature files are vendored. Keep the external checkout
  separate and read-only.
- Canonical Wiki: [PS1 Research](https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/wiki/PS1-Research.md)
  and [N64 PS1 Comparison](https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/wiki/N64-PS1-Comparison.md)
  remain the semantic evidence owners. **The Markdown copies are accessible
  using normal GitHub repository file retrieval** from
  `smeagol44/MKMSZ-Randomizer`, paths `wiki/PS1-Research.md` and
  `wiki/N64-PS1-Comparison.md`. Both were retrieved and reviewed at
  repository commit `09c96fd6dbd3e73ce7c227c7ab6708040158d4a9`.
  The original Task 2 attempt only tried Wiki-specific URLs, which were
  rejected by the connector; that was a retrieval-route limitation, not
  lack of access to the research. Subsequent agents should use the repository
  paths first. See [Wiki analysis landmarks](wiki-analysis-notes.md) and
  [the machine-readable evidence](wiki-landmarks.json).

## Setup (Linux)

Install a full JDK 21, Python 3.11 or 3.12 with venv, curl, unzip and sha256sum,
then run from the repository root:

```sh
# On Debian/Ubuntu, for example:
# sudo apt-get install openjdk-21-jdk python3-venv curl unzip
# Set JAVA_HOME and PATH if using an unpacked JDK.
TOOLS="$HOME/.local/share/mkmsz-psx-tools"
bash ps1/ghidra/setup.sh "$TOOLS"
export GHIDRA_INSTALL_DIR="$TOOLS/ghidra_12.1.2_PUBLIC"
source "$TOOLS/venv/bin/activate"
```

The bundled wheels allow offline Python dependency installation after the Ghidra
distribution is obtained. Setup uses curl's configured TLS trust; if a managed
environment has a custom CA, configure CURL_CA_BUNDLE rather than disabling
certificate verification. Download and analysis require a few GB of private
disk space and several minutes per full set of stages. GUI use is optional.

## Analyze the supplied copy

Use a new private work directory **outside the checkout** (preferred), or under
the existing ignored `build/` directory. Do not add it to Git. Avoid `make clean`
if using that directory. Work is disposable: reproducible inputs are the
pin/manifest, upstream sources and your local media, not Ghidra's .gpr/.rep files.

```sh
WORK="$HOME/mkmsz-ghidra-analysis"
PS1="/absolute/path/to/your/unpacked-files.zip"
CLI=ps1/ghidra/psx_analysis.py

# A local unpacked directory, unpacked ZIP, verified raw BIN or ZIP with a
# single original BIN (+ optional CUE) is accepted.
python "$CLI" --work "$WORK" prepare "$PS1"
# For an EXE by itself, request only the resident scope:
# python "$CLI" --work "$WORK" prepare /path/to/SLUS_004.76 --scope resident

python "$CLI" --work "$WORK" analyze resident
for stage in bridge earth fire fortress prison temple water wind; do
  python "$CLI" --work "$WORK" analyze "$stage"
done
```

You can prepare one overlay with `prepare INPUT --scope bridge` (includes
the EXE). Only the nine known files are read into local workspace copies. The
unpacked ZIP must have the EXE and OVERLAYS directory at its root; no movie
files are required. The full-track reader is intentionally specific to the
verified single 2352-byte-sector Mode 2 track in Task 1: it verifies the entire
track SHA-256, sync and duplicated subheader of the relevant Mode 2 Form 1
sectors, then the exact nine file digests at the already verified LBAs. It is
not a generic ISO or CUE parser, and it is **not** a disc rebuild. It never
modifies the original input. The checks reject other pressings/revisions and
modified files.

Each headless invocation writes `WORK/SCOPE.log`, a **separate** Ghidra
project under `WORK/projects/`, and an identity attestation only after a
successful analysis. Failed/incomplete projects must be rebuilt in a fresh
work directory. Existing projects are never overwritten by analyze. Open
one project per process; close the Ghidra GUI before querying that project.
The CLI validates the persisted executable hash, PSX language/loader, stage
block and full stage hash on each query. No automatic network uploads.

### Memory and stage identity

The native loader maps the 0xC8000-byte payload at
`[0x80010000, 0x800D8000)`, excluding its 0x800-byte header, and entry
`0x80090E70`. It maps the following RAM as uninitialized, including the
overlay window, and PSX hardware regions separately. The header initial GP
is zero and stack is 0x801FFFF0; runtime startup sets GP to 0x800D75AC and
clears `[0x800D7B40, 0x80130FF8)`. The first part of that BSS is in the EXE's
file-backed zero padding. The manifest records those startup observations
without pretending all RAM is initialized or globally forcing GP before crt0.
The loader's CODE block contains both code and data; its name is not a proof
of executable ownership. Runtime BSS subranges are not individually typed.

All eight overlays share `0x80130FF8`. Each stage is a **separate snapshot**
with the same original resident EXE plus precisely that stage's bytes at the
physical runtime VA. This retains useful resident call/data reference targets
without merging conflicting stage bytes. `MkmszStage.java` splits the originally
uninitialized RAM block before and after the image, initializes exactly the
authenticated overlay range, and marks the verified Bridge/Fire/Water/Wind
leading tables as non-executable data. The remaining bytes are a **code
candidate range**, not an assertion that every byte is code. The verified
entry hints from the external overlay manifest seed disassembly/functions;
interior/failed entries are reported rather than forcibly replacing
boundaries. Stage snapshots skip repeated PsyQ signature analysis; the resident
project is the authoritative SDK-name analysis.

Every query has identity `(platform=PS1, revision=SLUS-00476 USA, image, VA)`
plus file offset relative to its original EXE/overlay file. Never treat that
address as an N64 identity. Querying an overlay address under resident (or a
resident address under an overlay scope) is rejected. A stage graph may include
edges to resident functions, but resident-to-stage references in a snapshot
are **context-dependent**, not runtime proof that the selected stage is active
at every such call site. All indirect calls, callbacks and unread memory still
need investigation; no static xref claims gameplay reachability.

## Agent query interface

```sh
python "$CLI" --work "$WORK" info resident
python "$CLI" --work "$WORK" info bridge
python "$CLI" --work "$WORK" query resident 0x8004367C 0x80043694
python "$CLI" --work "$WORK" query temple 0x80130FF8
python "$CLI" --work "$WORK" query bridge 0x801310C0 --metadata-only
python "$CLI" --work "$WORK" graph resident 0x800323A8 --depth 2 --max-nodes 64
```

Stdout is JSON. Redirect output to a **private** file if needed. An exact entry
returns inferred C, instruction listing, body ranges and byte count, signature
and provenance, inferred parameters/storage, incoming entry refs, outgoing
instruction refs, direct callers and callees. `--metadata-only` avoids
decompilation and omits non-call outgoing refs/instructions. Interior and
undefined results include instruction and refs-to at the requested address;
the interior result includes the containing entry. Leading tables return
`data_table`. Graph follows direct call references within the chosen snapshot
with bounded depth and node count; unresolved external edges remain in the
edge list. It is not a complete indirect-call graph.

A decompiler timeout/error is explicit in the JSON response. A completed
decompilation is a Ghidra interpretation, **not original C, not a recovered
ABI, and not evidence of a matching implementation**. Use the reusable
`open_program`, `lookup`, `describe_function`, `info` and `graph` Python
functions directly for multiple queries in one JVM:

```python
import json
from pathlib import Path
import psx_analysis as psx  # add ps1/ghidra to PYTHONPATH
manifest = json.loads(psx.DEFAULT.read_text())
with psx.open_program(Path("/private/work"), "resident", manifest) as program:
    result = psx.lookup(program, 0x8004367C, "resident", manifest)
```

### Evidence import and quality checks

Audit the independent entries before adding hints:

```sh
python "$CLI" --work "$WORK" audit resident ps1/panel.tsv
python "$CLI" --work "$WORK" audit bridge ps1/panel.tsv
# Explicit local mutation: seed ONLY the Task 1 oracle-backed resident entries.
# The exact panel byte digest is pinned, not an arbitrary address list.
python "$CLI" --work "$WORK" seed-verified resident ps1/panel.tsv
python "$CLI" --work "$WORK" audit resident ps1/panel.tsv
```

The seed operation does not force extents, clear defined data, overwrite
existing/interior functions, rename symbols, assign signatures, or import N64
metadata as PS1 truth. It disassembles eligible, independently verified entry
hints and creates local function objects; it saves the database. It does not
rerun full analysis or claim a changed function body is verified. Run
additional Ghidra analysis as a separate investigation. Never seed all 85
candidate correspondence rows as if they were truth. Audit reports entry
status and Ghidra body bytes against the previous first-return window length;
these are useful checks, not a proof of identical control-flow extents.

To inspect an external annotation without trusting its name, use
`python "$CLI" --work "$WORK" external /path/to/MythologyKombat 0x80090E70`.
The CLI reads local `symbols.toml` and `seeds/ghidra_funcs.txt` without
copying their contents into this repository or auto-applying guessed names.
The external repository's seed list is a JAL scan, not a complete Ghidra
export; its symbol records include guesses. Use the pinned revision above.

### Canonical Wiki context (read-only)

```sh
# No Ghidra installation, project or prepared media needed for these lookups:
python "$CLI" --work "$WORK" wiki 0x80010000
python "$CLI" --work "$WORK" wiki 0x800114E8
python "$CLI" --work "$WORK" wiki 0x800D8150
# Omit the address to list all 63 reviewed landmarks.
python "$CLI" --work "$WORK" wiki
```

The command reads the pinned [Wiki landmark file](wiki-landmarks.json),
checks the selected analysis manifest's target identity and reports source
paths/revision, evidence class, kind and file offset when applicable. It does
not read/authenticate game bytes or query/write a Ghidra database. In particular,
runtime-only data has no file offset and startup-cleared file-backed RAM does
not prove runtime values. A Wiki code hint is not a verified function start,
body, name, or signature for Ghidra; data anchors and call sites must not
be seeded as functions. Unsized landmarks are point addresses, not inferred
extents. See [the follow-up notes](wiki-analysis-notes.md) for interpretation
and priority investigation leads.

## Tests

```sh
python ps1/ghidra/test_analysis.py
# With the pinned environment active:
python ps1/ghidra/test_analysis.py --smoke
```

The unit tests construct a fresh original synthetic PS-X EXE and fake Mode 2
Form 1 sectors, checking headers and digest/track rejection. The smoke test
constructs tiny original MIPS I functions (CC0 test fixture), does actual
headless imports, checks decompilation and direct call xrefs, and imports two
different stage images at the same address. It verifies that the table is
non-executable, identity/file offset is correct and the two disassemblies
differ. No proprietary fixture is needed. The Wiki follow-up adds a third pure
unit test for target isolation, data-span lookups, data versus code classification,
file-backed versus runtime-only storage and candidate provenance. The original
Task 2 validation record below is historical; Ghidra was not rerun for the
read-only Wiki metadata addition.

## Validation record (2026-12-17)

Local tests used the user's clean USA inputs, with all output kept out of Git.
Tool download hashes matched the pinned releases. JDK 21.0.13.1+2, Ghidra
12.1.2, PSX loader 2026.11.29 and PyGhidra 3.1.0 were installed and used,
not merely specified. The pure unit suite passed (2 tests) and the actual
synthetic headless/PyGhidra smoke passed twice. The full BIN ZIP passed
the original-track SHA-256 and all nine per-file hashes; the extracted
files compared byte-for-byte equal to those prepared from the unpacked ZIP.

Headless analysis succeeded on all nine projects. The loaded resident block
was exactly `[80010000,800D8000)`; the native loader selected PSX little-endian
language and its Program Information reported **PsyQ Version 4.0.0**. That
agrees with Task 1's independently checked markers/masked signatures.
The compiler remains unknown; the Ghidra compiler spec ID `default` is not
an identification of the original compiler. Other loader versions may produce
different function counts. The analysis emitted warnings for uninitialized
memory accesses and some unresolved P-code; those are retained in private logs.

| Image | Ghidra functions in image* | Exact Task 1 panel entries | Same byte count as first-return window | Verified entry hints: exact / complete decomp |
| --- | ---: | ---: | ---: | ---: |
| Resident (unseeded) | 1,552 | 32/68 | 32/68 | 12/15 entry, not all queried |
| Resident (oracle-seeded) | 1,555 | 35/68 | 35/68 | 15/15 and 15/15 |
| Bridge | 27 | 1/4 | 1/4 | 1/1 and 1/1 |
| Earth | 28 | 0/4 | 0/4 | 2/2 and 2/2 |
| Fire | 23 | 1/4 | 0/4 | 1/1 and 1/1 |
| Fortress | 22 | 1/4 | 0/4 | 3/3 and 3/3 |
| Prison | 27 | 0/4 | 0/4 | 2/2 and 2/2 |
| Temple | 29 | 1/4 | 1/4 | 2/2 and 2/2 |
| Water | 24 | 1/4 | 1/4 | 2/2 and 2/2 |
| Wind | 32 | 0/4 | 0/4 | 1/1 and 1/1 |

*Counts are Ghidra function objects whose entries lie in the requested
file-backed range, not a function census or decompilation coverage. Resident
and stage counts exclude RAM/BIOS/external entry objects. Analysis in a stage
snapshot uses both its resident and stage ranges but only stage-owned entries
are counted here. Stage panel entries are **candidate** correspondences, not
verified entry hints.

All 14 independently recorded stage hints became exact Ghidra entries and
returned complete decompiler output. All four leading tables were verified
non-executable and returned `data_table` on a direct query. All 15 oracle
resident entries had identical byte counts to Task 1's first-return windows
after explicitly seeding the three absent entries; all 15 returned complete
decompiled output. In the baseline 12/15 were present; the new seed operation
reported 12 already-present and 3 seeded, no forced boundary replacements.
Querying a representative resident function produced a direct-call graph
with 6 nodes, 10 edges at depth 2. All reported data are local observations,
not assertions of signature correctness, cross-platform behavioral
equivalence, original C, or completeness.

There is significant remaining boundary work. Only 5/32 stage candidate
panel addresses are exact Ghidra entries (three also match the prior
window length). Across the 100 rows, 40 are exact after the **15 oracle-only**
seed pass; 38 have the same byte count. Missing entries and differing extents
are review leads. In particular, do not mistake a speculative first-return
window for a validated function, or promote a candidate just to raise the
count. Further work should inspect control flow and indirect-entry evidence
rather than flatten overlays, guess signatures or assume the N64 panel
automatically transfers.

N64 ROMs were not rebuilt; no N64 files or root build scripts are changed.
The current three-build regression remains Mark's existing review procedure.
