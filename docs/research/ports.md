# Cross-platform evidence

This page records the first milestone. See [Task 2](../campaigns/tasks/task2.md) for the updated counts, experiments and open questions.

## Inputs and procedure

Use the unpacked-files ZIP with SYSTEM.CNF, SLUS_004.76 and OVERLAYS at its root. The tested ZIP SHA-256 is `932790e05011acd0560ac490fa6a6930d17e6781d09e2965beb672a6bab576b2`. Archive compression can change, so the script gates on content. The EXE SHA-256 is `45a937ac7785af328ae90cba37924b7b7c423ef01c28c116f193e1c1c0d0f1cd`. The EXE is 821,248 bytes with an 0x800-byte header, load address 80010000, payload size C8000, entry 80090E70 and initial sp 801FFFF0. Eleven aligned Ps records have version word 4000, consistent with MythologyKombat's PsyQ 4.0 lead. The original track, LBA adjacency and disc checksums cannot be verified from this ZIP.

Install the research requirements and use the repository revisions in [sources](sources.md). Linux requires a C++20 compiler for the PSXRecomp analyzer. This builds only the offline analyzer in our own build directory. All external checkouts stay read only.

```sh
export ROM=/absolute/path/to/MKMSZ.z64
export PS1=/absolute/path/to/MKMSZ_PS1.zip
export MYTH=/path/to/MythologyKombat
make analyzer PSX=/path/to/psxrecomp CORE=/path/to/mips-recomp-core
make ports ANALYZER=build/psx-analyze
make behavior
```

Without ANALYZER, the optional baseline uses heuristic starts alone. Its results differ. The analyzer invocation writes a local copy of the authorized executable under build/ and passes only that path and the seed list to the external program. No media or generated PS1 C belongs in Git.

## What MythologyKombat contributes

- Checked its game.toml against the EXE, then validated all 21 file-backed word checks, eight full overlay digests and four leading-table digests from aot/overlays.json. Bridge, Fire, Water and Wind begin with 32, 27, 83 and 102 address words respectively. They are excluded from PS1 instruction comparison. The other four begin at file offset zero. N64 text starts at the raw overlay base for all eight.
- Independently identified nine PS1 reads at 800861D4 followed by copies through 8009F31C, using the pointer at 80015134 and size lookup at 800861BC. Fire has two paths. The checked PS1 size table at 80013264 agrees with each stage file. In this set only, the N64 IDs 9B–A2 equal PS1 IDs 87–8E plus hex 14. The N64 synchronous loader writes directly into 802ECE30. PS1 uses 80130FF8. See build/stage_loads.tsv.
- Of 1,177 seeds, 1,175 come from a fresh direct JAL target scan plus entry. The two additions are 80032760 and 8003A674. The supplied seed file is not a complete Ghidra export. The 453 symbol records contain 443 marked guessed and ten marked confirmed by that project. No name is imported as N64 truth.
- PSXRecomp emitted 2,282 rows. We excluded three labeled data, then restricted resident comparison to the provisional game range [80015EC0,80090E68). The analyzer also found callback starts missing from direct calls, including the PS1 pickup manager. The host port's generated SLUS dispatch source, full Ghidra export and live traces are absent from the checkout. Its release status does not verify N64 behavior.

## Automatic search

The search merges JALs, post-return starts, stack setup candidates and seeds. It ends each search window at the first return plus delay slot within 512 words. It filters invalid instructions, ignores zero words, folds likely branches, retains immediate loads and compares opcode sequences using normalized Levenshtein similarity. Only reciprocal best hits scoring at least 0.80 with a margin of at least 0.04 over the runner-up on both sides survive. The algorithm intentionally tolerates PS1 load-delay nops and different register allocation. It loses meaningful data flow and cannot validate a correspondence by itself.

| Scope | N64 windows | PS1 windows | Candidate pairs |
|---|---:|---:|---:|
| Resident | 2,385 | 1,355 | 721 |
| Water | 21 | 22 | 11 |
| Bridge | 49 | 53 | 22 |
| Fortress | 31 | 29 | 11 |
| Prison | 42 | 39 | 13 |
| Temple | 36 | 40 | 14 |
| Wind | 61 | 66 | 19 |
| Earth | 61 | 61 | 30 |
| Fire | 27 | 29 | 12 |

The 853 ranked pairs in build/candidates.tsv include possible interior starts, overlapping windows and false positives. No estimate of shared source percentage follows. The matcher does not consult the 17 Wiki anchors until scoring finishes. It recovered 12, returned no conflicting top candidate and abstained on pickup manager, enemy command, enemy parameters, enemy construction and text width. This small hand-selected regression panel cannot estimate general precision. Inspect build/wiki_pairs.json.

## Checks beyond similarity

Six 48-byte pickup callbacks (N64 800388FC, PS1 800547CC, stride 30 hex) have ten of twelve words identical after endian conversion. The other two words in each are JALs to the verified inventory pair and the respective sound call sites. Item arguments in order are 1, 6, 3, 2, 4, 5. This validates call-site correspondence, without claiming identical sound implementations.

The following entry pairs passed paired runs of the original instructions against independent expected register or memory results. The five inventory checks use N64 800A600C and PS1 800ACE28.

| Operation | N64 | PS1 | Test |
|---|---|---|---|
| Count | 800741B4 | 8004B004 | All 1,024 occupancy masks |
| First occupied | 80075320 | 8004BF6C | All masks, untouched output on empty |
| Insert | 80075448 | 8004C0B0 | All masks, item 7, first empty slot or failure |
| Sanitize | 8007AD00 | 80051DC8 | 259 uniform arrays, including signed boundaries |
| Restore defaults | 8007AD4C | 80051E18 | One synthetic ten-word template |
| Initialize animation rate | 80031724 | 80043958 | All 65,536 halfword inputs with neighboring canaries |

The rate initializer follows the controller pointer at 802ECE20 on N64 and 800D8118 on PS1. Period and countdown are +6A6/+6A8 on N64 and +3A6/+3A8 on PS1. Both prime countdown to 1 except for period FFF, which preserves FFF. The next routines at 8003174C and 80043980 independently use those fields and load pointers at +6E0/+6E4 versus +3E0/+3E4. This local 300 hex difference is unsafe as a general structure conversion rule.

Unicorn uses big- and little-endian MIPS32 with synthetic memory and a return sentinel. This checks final outputs for the exercised integer paths. It does not reproduce R3000 load-delay timing, the VR4300 pipeline, OS scheduling, hardware, or gameplay. Other registers and writes outside the inspected locations are not exhaustively checked. Run hardware or emulator traces before broader semantic claims.
