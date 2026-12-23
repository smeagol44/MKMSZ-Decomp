# Reconstruction and evidence

This page records the first milestone. See [Task 2](../campaigns/tasks/task2.md) for the updated counts, experiments and open questions.

## Binary identity

The clean ROM is 0x1000000 bytes, magic 80371240, internal title MK_MYTHOLOGIES, game ID NMYE, revision byte 0, header pair C34304AC 2D79C021, entry 80000400. SHA-1 is `ef3df4e1496260d44c44ab7dd145751141f11c60`. The SHA-256 in the README matches the independently maintained MKMSZ-Ghidra configuration. The build authenticates the entire file before disassembly. It does not repair checksums or normalize byte order.

## ROM coordinates

All numbers below are hexadecimal and intervals exclude the end. See [layout.tsv](../../config/layout.tsv) for top-level splits, [files.tsv](../../config/files.tsv) for every occupied row and [overlays.tsv](../../config/overlays.tsv) for code cuts. The expanded map has 181 disjoint regions. The build rejects gaps, overlaps, incorrect lengths and individual byte differences before publishing an output.

| ROM range | Evidence and treatment |
|---|---|
| 0–40, 40–1000 | Header and boot block, preserved |
| 1000–1050 | Maintained startup assembly. Clear 238A70 bytes from 800B43C0 up to 802ECE30, set sp to 802E83C0, jump to 80000450 |
| 1050–98E70 | Resident CPU text candidate, VA = ROM + 7FFFF400. Last CPU return and delay slot precede RSP boot |
| 98E70–98F40, 98F40–99D60 | RSP boot and audio text windows. Audio task construction at 8007D59C loads boot 80098270, text 80098340 and data 800A94D0 |
| 99D60–9B128 | F3DLX.Rej 1.21 text. Graphics task at ROM 9B148 and five checked descriptors at AA390. Initial IMEM 1080, then overlay 0 at 1000 and overlays 1–3 at 18C0 |
| 9B128–9B140 | 24 zero bytes after the final graphics extent. Ownership unresolved |
| 9B140–B4FC0 | Resident initialized data, task templates, tables, strings and RSP data. The audio task requests 800 bytes from AA0D0, overlapping the graphics data window at AA390. The file partition cuts at AA390 without asserting an exclusive audio object length. The graphics version string is at AA640 |
| A5010–A5820 | Nested in resident data. 172 big-endian triples with start, end, flag. Recreated from 143 occupied rows (85 flag 0, 58 flag 1), zeros at 00–1B and 92. AB is the last coherent row. The next words fail bounds and flag checks |
| B4FC0–E6610 | Eight raw stage packages sharing VA 802ECE30. Separate code/data cuts below |
| E6610–947C80, D2DA50–EF6B60 | Remaining packages, all extents 16-byte aligned. Kept in original physical order even when IDs differ from that order. Flag 1 goes through 8007C5D0, as confirmed by the matched loader. Internal formats remain partial |
| 947C80–976D40 | SN64 header and control bank. Patch slot span, 740 subpatches, 598 waveforms, loop header, 60 loop records of 30 bytes each (hex), 598 predictor books of 264 bytes each (decimal) |
| 976D40–9B0650 | SSEQ header, 590 definitions at 976D60 and tracks at 979240. The maximum offset plus length reaches 9B0650 |
| 9B0650–D2DA50 | Sample table. Maximum of 598 referenced sample ends equals the next package start |
| EF6B60–1000000 | Uniform FF tail generated from size |

The Wiki's stock geometry package IDs are 2C, 35, 3A, 41, 48, 4E, 65, 6F, 74, 7A, 7F, 86. All have decoding flag 1. Treat these roles as leads until each decoded payload is verified here. The title package 5E and the original inventory live at their stock locations. Randomizer cave and allocation choices are excluded.

## Stage identity and code denominator

The build checks the original caller sequence for each stage ID, the construction of 802ECE30 and the call to 80065D64. Independent Ghidra overlay digests and first-16-byte entry guards can also be applied. Text cuts use the last observed jr ra plus its delay slot, adjacent data patterns and clean instruction decode. A return can precede another tail block. Neither these checks nor successful assembly prove all boundaries. The RSP ranges, IPL, data and resources are outside this CPU denominator.

| Stage | ID | ROM start | CPU end | File end | Loader PC |
|---|---|---|---|---|---|
| Water | A1 | B4FC0 | BAAB4 | BAF60 | 8000F8C4 |
| Bridge | 9B | BAF60 | BFF30 | C0330 | 800118C8 |
| Fortress | 9E | C0330 | C4828 | C4C70 | 8001227C |
| Prison | 9F | C4C70 | CA02C | CA510 | 800100CC |
| Temple | A0 | CA510 | CEF30 | CF160 | 8000E20C |
| Wind | A2 | CF160 | D7F60 | D8B90 | 8000F164 |
| Earth | 9C | D8B90 | E1274 | E1B80 | 8000E934 |
| Fire | 9D | E1B80 | E5E18 | E6610 | 800109F0 |

Rabbitizer decodes all 202,957 words in the nine selected regions. GNU as reassembles them with no raw instruction fallback. The 80-byte startup range brings the total to 811,908 bytes. The nine windows have 1,215 distinct internal direct-call targets counted by scope, 2,504 returns and 1,948 downward stack adjustments. These disagree for good reasons including callbacks, leaf routines and multiple exits. No single number is the function count. All percentages include SDK code, possible inline data and alignment in the windows.

## Compiler and linker experiments

The original build appears mixed. In the sampled main region at ROM 1000–7D000 the move-like R-type encodings with rt zero include 6,282 addu and zero or. In 7D000–8B100 the counts are 214 and 706. These counts are hints, including arithmetic that may have other purposes. The much stronger evidence is actual compilation.

| Toolchain setting | O1 | O2 | O3 |
|---|---:|---:|---:|
| GCC 2.7.2, 34 attempts | 14 | 34 | 30 |
| IDO 5.3, 2 attempts | 1 | 2 | 2 |
| Total, 36 attempts | 15 | 36 | 32 |

The panel is deliberately selected and tuned. It does not identify a unique historical compiler version. GCC uses the decompals MIPS cc1 with -G 0 -mgp32 -mfp32 -mips3 and the paired GNU as 2.6 with -g. That assembler flag disables branch swapping. Without it, repeated epilogues moved the stack adjustment into the return delay slot. Modern as also encoded several move aliases as or where the original uses addu. The compatibility pass fixes the old ELF symbol table's first-global index and verifies all section contents are unchanged.

For a single-function GCC unit, compare the default trial with
`python3 tools/workpkg.py try PACKAGE KEY SOURCE --profile 'gcc2 -g'`.
This adds `-g` to **cc1**. The assembler flags stay the same. The synthetic
fixture in `tests/toolchain/test_debug_profile.py` gains a `nop` between a load and
`mul.s`. Statement boundaries can affect padding, so preserve the tested source
layout. The fixture establishes no address rule or game match.

For a [catalogued switch](../campaigns/tasks/task10-switches.md), use the same profile or
append `--debug` to `workbench.py check`. Keep the function in its own unit.
The linker places the compiler's read-only vectors while discarding debug
records. Exact trials and maintained matches must pass the ordinary dispatch,
relocation and ordered target checks. Integration checks that the base supports
the combination and still has the same table records as the trial.
The separate `accept-tail` path still uses `gcc2` or `ido2`.

Use the usual `--state` and `--owner` to record an exact trial. Integration
keeps `gcc` in `config/functions.tsv` and adds just the unit name (without
`.c`) to `config/gcc_debug_units.tsv`. Use a base containing this file.
The maintained build assembles the whole unit with line labels intact,
rejects unrelated data definitions and discards the debug and line sections at link
time. Only the relocated function's bytes enter the mixed build. Confirm
the package match and run full-ROM verification on the ROM host.

IDO in MIPS I mode reproduces the byte-fill routine at 8007CBD0 and the WESS callback at 8007DA34. Separate IDO 5.3 and 7.1 probes both reproduced the callback instruction ordering in MIPS I. In MIPS II the generated constant setup moved before the return. The observed ABI uses a0–a3, a caller argument area, 32-bit pointers, v0 results and explicit delay slots, consistent with o32. No recovered compiler banner or original link map establishes the exact host linker. The reconstruction uses GNU ld with distinct load addresses and intentionally overlapping VMAs. It verifies file offsets independently and never disables ROM range checks.

Each compiled function is linked at its own address. Its ELF symbol size excludes assembler alignment. Matching requires equal size and every byte equal after relocation, including calls and delays. The mixed assembly embeds those already-linked compiled bodies. Nonmatching C stays in source with status `nonmatch` and uses generated assembly in the build. Changed status fails verification until reviewed. All 36 current attempts match, including five stage callbacks. Signature declarations model used registers and observed field accesses. They do not imply original C types, complete behavior outside observed inputs or symbol provenance.

## SDK library

[Omega XVIII](../campaigns/omega/18/omega18.md) links the whole library from external
sources and settles the points this section used to leave open: a GCC build slightly
older than 2.0I, with assertions active. The probe below is the older method. It
remains for the PFS experiment and as a search aid.

### Masked probe

Run `make sdk ROM=/path/to/MKMSZ.z64 ULTRA=/path/to/ultralib`. The pinned ultralib checkout is read only. The script compiles 15 units for each H/I/J/K/L configuration, retaining instruction bits and masking only ELF-declared HI16, LO16 and target-26 operands. It searches for each sufficiently anchored signature across resident code. See `build/sdk.json`.

H and I each returned 15 unique hits in 18 function records. J returned 13 in 19, K and L each 13 in 20. H/I discriminate via osInitialize at 8008EE50 (528 bytes, 37 relocations) and osAiSetFrequency at 8008A3D0 (296 bytes, seven relocations). osCreateThread at 8008ECD0 is shared. The H/I panel missed osAiSetNextBuffer, osContStartReadData and __osPackReadData. These are source-configuration probes with controlled flags, including NDEBUG and FINALROM. Upstream full archive flags vary. H especially is exploratory. A specific SDK revision remains unresolved. A separate n64sym scan corroborated several thread addresses and emitted conflicting address aliases, so no automatic bulk renaming was applied. SDK signature hits contribute zero matched C bytes.

### GCC conversion doubles

For one isolated GCC unit, `config/gcc_doubles.tsv` records the scope,
`ldc1` site, data VMA and SHA-256 of the referenced double. Use ordinary
`gcc2` in a package trial or `workbench.py check`. The assembler can
introduce this data from `li.d` even when cc1 emits no section directive.
The verifier requires a local HI16/LO16 pair with zero addend, the linked
load at the catalogued address, the expected eight bytes and zero padding.
Only the eight verified bytes replace data in mixed and external SDK builds.
Additional literals, switch vectors in the same unit and other pool layouts
need separate evidence.

At 80071498 the load at 800714B4 references 2^32 at 800AD790 for unsigned
conversion. The fallback at 80089BC0 takes the square root of the float
argument and returns a float. The linker alias `sqrtf` lets GCC recognize
the built-in. This is a build label, with no claim of original naming.
