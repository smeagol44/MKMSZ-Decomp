# PS1 Task 1 | USA baseline and cross-platform evidence

Tested on N64 base 69bf2a5. All new work lives here. The supplied PS1 boot file assembles exactly and reinserting it into a regenerated Mode 2 track gives zero differing sectors. The process requires private source media. No extracted bytes, generated assembly, compiler binaries or game images belong in Git.

## Rebuild the EXE from the unpacked ZIP

Run from a clean repository root on Linux with Python 3.12. Set PS1 to the unpacked-files ZIP containing SLUS_004.76 at its root. This mode needs no BIN, CUE, N64 ROM, external checkouts or pre-generated assembly.

```sh
set -eu
export PS1="/absolute/path/to/MKMSZ_PS1(Uhpacked_ISO).zip"
python -m pip install -r requirements-research.txt ziglang==0.13.0
python ps1/baseline.py --exe-only "$PS1"
```

The command verifies the input digest and header, generates build/ps1/boot.s, assembles it and compares all 821,248 bytes with the ZIP member before writing build/ps1/boot.rebuilt. Expect `EXE verified` and the SHA-256 below. Both modes regenerate boot.s, so save local assembly edits separately.

## Optional full-track and research checks

The full-track check re-encodes sectors from the original BIN with the rebuilt EXE substituted. It retains the original filesystem and all other user data. It does not build a filesystem from extracted files.

Use the same Python environment and PS1 variable. For the track check install g++ (C++17), set BIN and CUE to the original single-track pair and MYTH to the first checkout below. For the remaining research checks set ROM to clean N64 USA Rev 0 and SIG to the second checkout.

* [PAumedes/MythologyKombat](https://github.com/PAumedes/MythologyKombat/tree/a7bda2c663ef870153a14c389b6d0b03aa59ae26) at a7bda2c663ef870153a14c389b6d0b03aa59ae26
* [lab313ru/psx_psyq_signatures](https://github.com/lab313ru/psx_psyq_signatures/tree/e9e46e7e133ef275a79bfce650924f98edb086bc) at e9e46e7e133ef275a79bfce650924f98edb086bc

```sh
set -eu
python ps1/baseline.py "$BIN" "$PS1" "$MYTH" --cue "$CUE"
python ps1/sdk.py build/ps1/boot.rebuilt "$SIG"
make ps1-panel ROM="$ROM" PS1="$PS1" MYTH="$MYTH"
python tools/behavior.py "$ROM" "$PS1"
python tools/port_checks.py "$ROM" "$PS1"
python ps1/task11.py "$ROM" "$PS1"
```

For the compiler experiment use the SHA-pinned cc1 and as from [bootstrap](../tools/bootstrap.sh). Run `python ps1/compiler.py` with those tools installed. On hosts without native i386 execution add `--runner /path/to/qemu-i386-static`. Override tool paths with `--cc1` and `--assembler`. This experiment does not require IDO.

## Media identity and sector re-encoding

The CUE describes one MODE2/2352 track at index 01, 00:00:00. The BIN is 538,586,832 bytes, 228,991 sectors. Size, MD5, SHA-1 and CRC32 match MythologyKombat game.toml. [TASVideos](https://tasvideos.org/1427G) independently lists the same USA SHA-1. This establishes the dump identity within these references. Subchannel data and physical mastering are outside the BIN.

| Digest | Value |
|---|---|
| BIN CRC32 | 83988529 |
| BIN MD5 | 8a75edba7855618f8f61338daef1be1d |
| BIN SHA-1 | bf5803d35aa7f55dc60bebbac645fc0d4e99c978 |
| BIN SHA-256 | 71d0e9785d7326e14b3b3745c739a355c79ddb8b64922b520571b59e465b7054 |
| SLUS_004.76 SHA-256 | 45a937ac7785af328ae90cba37924b7b7c423ef01c28c116f193e1c1c0d0f1cd |

The ISO 9660 walk from LBA 16 finds 211 files. All 183 actual disc files in the unpacked ZIP from [the previous study](../docs/research/ports.md) compare equal. MOVIES/filelist.txt is external metadata. The missing 28 movies prevent reconstruction from that ZIP alone. SYSTEM.CNF selects SLUS_004.76 at LBA 23, 401 sectors including the header.

[assemble.py](assemble.py) generates a flat source in ignored build/ps1/boot.s. LLVM's MIPS I assembler emits one little-endian text section with no outstanding text relocations. All 821,248 bytes match, including the 2,048-byte header. To reassemble edits without extracting again run `python ps1/assemble.py build/ps1/boot.s`. Rerunning baseline regenerates the source. Keep edits separate. Branch operands are byte displacements and jump operands encode the low 28 address bits. Layout changes require relocation work.

Of 205,312 file words, 144,964 assemble through mnemonics. The others use explicit word directives. The provisional decode interval [80015EC0,800A4000) can contain data and the remainder can contain code. This is a round trip, with no claim of a complete code map, original object boundaries or C coverage.

[sectors.cpp](sectors.cpp) substitutes the assembled EXE at LBAs 23–423, retains one XA subheader and the remaining user data per sector, and regenerates synchronization, BCD addresses, mode and duplicate subheaders. It regenerates EDC and P/Q parity on 203,619 Form 1 sectors. Computing EDC on Form 2 initially changed exactly 25,372 sectors. Their final four bytes are all zero on this pressing. Preserving that convention gives **0 / 228,991 differing sectors**. The default streams the output through SHA-256. Add `--save-track` to baseline once to create build/ps1/track.bin and run `cmp "$BIN" build/ps1/track.bin`. Both checks passed. An independent filesystem authoring build would still need a layout manifest for timestamps, directory order, padding, system area and XA interleave.

## Runtime layout and overlays

The North American PS-X EXE loads 0xC8000 bytes at [80010000,800D8000). PC is 80090E70, initial GP zero, header stack 801FFFF0. SYSTEM.CNF separately specifies 801FFF00. Startup reads its own stack value, so these are distinct observations. The decoded startup confirms MythologyKombat docs/EXE_OVERLAYS.md. GP becomes 800D75AC, and startup clears [800D7B40,80130FF8) despite zero header BSS fields. The first 0x4C0 bytes overlap zero-filled payload. The heap argument at 80090F00 is 80130FFC, inside the overlay window. Investigate actual heap consumers before reserving storage there.

All eight stages reuse 80130FF8. The previous ZIP-only adjacency check is now closed. BRDGDEMO.BIN occupies LBA 210250 immediately before BRIDGE.OVR. The two demo BINs stay outside the eight code images.

| Stage | PS1 ID hex | LBA | Bytes | Leading table bytes |
|---|---|---:|---:|---:|
| Bridge | 87 | 210251 | 23164 | 128 |
| Earth | 88 | 210263 | 37516 | 0 |
| Fire | 89 | 210282 | 20800 | 108 |
| Fortress | 8A | 210293 | 19874 | 0 |
| Prison | 8B | 210303 | 23256 | 0 |
| Temple | 8C | 210315 | 19100 | 0 |
| Water | 8D | 210325 | 28052 | 332 |
| Wind | 8E | 210339 | 46888 | 408 |

The existing [ports checker](../tools/ports.py) reconfirmed 21 resident word checks, eight image hashes, four excluded tables and nine read/copy paths including two Fire paths. Read 800861D4, size lookup 800861BC, copy 8009F31C and destination pointer 80015134 distinguish PS1 staging from N64 direct loads at 802ECE30. Only these eight IDs have a verified +0x14 N64 translation. MythologyKombat reports runtime evidence for Temple. We did no new gameplay boot. Its 1,177 seeds overlap 1,175 JAL/entry roots. Its 443 guessed and 10 confirmed symbol records remain external annotations.

## SDK and compiler

Eleven aligned Ps markers contain version bytes 40 00. Our independent [signature scan](sdk.py) accepts word-sized signatures of at least 32 bytes with an eight-byte fixed anchor, full masked equality and one aligned location. It deduplicates starts and counts the union of matched spans including masked bytes. Across 16 sets, 400 leads with 100 starts and 76,820 bytes, followed by 370 with 80 and 48,004. Set 410 gives 26 and 11,168. The 2MBYTE startup at 80090E68 recurs across releases. These counts use different filters from MythologyKombat docs/SYMBOLS.md. **PsyQ 4.0 is the best library fit.** Mixed libraries remain possible.

The [actor experiment](actor_probe.c) adapts the arithmetic in src/n64/resident/mixed/actors.c to the field accesses exercised by port_checks. GCC 2.7.2 cc1 -mips1 -mel -O2 and GNU as 2.6 -EL -mips1 reproduced four complete PS1 leaves at 8004367C, 80043694, 800436F8 and 80043710 (104 of 248 probe bytes). The bottom and right variants differ in scheduling. O3 and O2 with debug info also matched four. O1 and disabling both scheduling passes matched none. The four pairs share two closely related shapes. This supports GCC compatibility and does not uniquely identify the shipped compiler or flags. Next compare competing period compilers on larger non-leaf routines. No probes are promoted into the build.

## Cross-platform panel

Use `make ps1-panel` for the historical comparison. Fetch the history
through 69bf2a5 first if the checkout is shallow. The target reads
the original N64 manifest from Git, validates its digest, reruns selection
and the probes, and compares `build/ps1/panel-task1.tsv` to the pinned panel.
The N64 manifest affects both candidate eligibility and the unintegrated
bonus. With the #98 manifest the live command
`python ps1/panel.py "$ROM" "$PS1" "$MYTH"` retained all 15 oracle pairs
but replaced 15 other pairs. It writes a fresh **research** sample to
`build/ps1/panel.tsv`. Never replace the seed panel with that file.

[panel.tsv](panel.tsv) fixes 100 scoped pairs, with 68 resident and four per stage. The 15 oracle rows reuse inventory, animation, actor and text tests. The remaining 85 are **candidate correspondences**. The search without the optional analyzer yielded 860 resident and 132 stage candidates. Of 17 Wiki anchors, 11 agreed and six were absent. The earlier analyzer-enabled run has a different denominator.

* Each window ends at the first return and delay slot within 512 words. Early exits, data and aliases can mislead. n_words and p_words are window lengths. The candidate filter requires at least 16 words, reciprocal rank at least 0.85 and margin at least 0.04 in both directions, plus entry evidence on each platform. It favors longer windows and sites absent from the N64 implementation list. Windows cannot overlap within a scope. Selection precedes dynamic probing.
* shape compares nonzero primary opcodes with SPECIAL function codes using normalized Levenshtein similarity. Median 0.95615 across 100. rank uses the repository's branch folding and selected literal preservation. effects compares direct calls and non-SP-based store opcodes in order. A dash means neither window has those effects. **77 of 85** candidates have equal nonempty effect sequences. These metrics discard addresses and most operands.
* n_jal and p_jal count direct calls. With equal counts, mapped counts positional N64 calls with a proposed non-self target mapping from the larger pool or oracles. agree counts equal PS1 targets. 486 of 524 such calls agree across 72 comparable rows. These are correlated checks. Repeated call sites and the candidate map preclude interpreting the ratio as precision.
* Three Unicorn probes per row use two synthetic buffer patterns and one scalar argument set. Calls return zero or a synthetic pointer. paired counts runs returning on both sides within 1,500 instructions. Faults and escapes are inconclusive. events counts equal ordered call and non-stack store traces, retaining store widths and small values. nonempty excludes empty matches. v0 counts equal final registers, which may be incidental for void routines. Of 300 trials, 84 paired across 34 rows, 81 had equal traces, 48 equal nonempty traces and 81 equal v0. 800145D8/800313CC diverged on events and 80037944/80053890 on v0. No equivalence inference for incomplete runs. The harness lacks real globals, devices, load-delay timing and callee semantics.
* Independent existing tests passed 3,332 inventory cases, 65,536 animation inputs, 320 actor cases and 768 text cases. The text oracles expect platform differences and found 384 distinct outputs. These counts apply only to their fixtures. No whole-game similarity or decompilation percentage follows.

## Immediate N64 evidence

[task11.py](task11.py) exercises original instruction slices on synthetic state. See the [open N64 questions](../docs/campaigns/tasks/task11.md).

1. N64 800786C0 and PS1 8004F8D8 retain incoming s3 for IDs 6 and 7 and the tested out-of-range values. Both dispatchers pass it through a2. Two sentinels and 12 IDs gave 24 paired checks. Trace the first accepted save record and prior s3 before proposing initialization. A default label would change these paths.
2. The analogous controller allocation sites at 8005F2A0 and 8007CAD4 call 8002830C and 8003846C. With zero free heads the real allocators return zero. PS1 stores 1 at address 408 hex in the jump delay slot at 8007CAFC. N64 reloads the result after cleanup and stores 1 at 708 hex at 8005F2EC when cleanup is modeled as preserving the result global. The N64 test skips 80024B00 and resumes at its return address. The test maps low memory and begins at the calls. It cannot prove real exhaustion, cleanup side effects or hardware behavior. Keep the N64 assembly pending caller and pool invariants.
3. 8006D204/8008D22C has equal nonempty traces on all three probes but only two of three proposed call targets agree. Check the third mapping and stage ownership before interpreting writes into overlay RAM. Keep bank identity even for resident references.

## Repository proposal

Leave root src, asm, config, tools and Makefile as the N64 target. Grow ps1/ with its own config per serial and hash, resident and per-stage source trees, local build entry and separate tests. Put all derived media under ignored build/ps1. Record identity as platform, revision, image and virtual address plus file offset. Stage tables and trailing data need independent extents.

After review, share only evidence schemas, pure comparison utilities and validated behavioral fixtures. Keep startup, scheduling, ABI, endianness, packed data views, SDK calls and disc or cartridge I/O target-specific. Require separate executable, overlay and track comparisons. Establish per-image executable intervals and exclusions before reporting PS1 C coverage. First follow-up should recover full control-flow boundaries and indirect roots for the panel, then validate the four GCC leaves in a linked mixed build.

## Task 3 — whole-function correspondence acceleration

See the [ranked evidence, expanded panel and reproducible validation](task3/README.md). This follow-up is comparative research only; existing panel rows and N64 implementation status remain unchanged.

## Prism I — research foundations

[Prism I](../docs/campaigns/prism/prism1.md) consolidates this research and adds:

* timing correspondence ([prism_timing.py](../tools/prism_timing.py));
* resource-family comparisons ([prism_assets.py](../tools/prism_assets.py));
* a scoped [pairing ledger](prism1/correspondences.tsv) of 80 rows covering
  timing, RNG seeding, character banks, stage files and pickup callbacks.

Both tools read the same private inputs as Task 1 and print counts only.
They do not change the panel, the Task 3 rows or the N64 status.

## Prism II — time and motion

[Prism II](../docs/campaigns/prism/prism2.md) adds, with the same private inputs:

* motion, camera, pacing and input probes on both executables
  ([prism_motion.py](../tools/prism_motion.py), with a software geometry unit
  in [gte_model.py](../tools/gte_model.py));
* enemy decision tables and routines ([prism_engine.py](../tools/prism_engine.py));
* collision records, scenery animation and enemy placement
  ([prism_world.py](../tools/prism_world.py));
* TXD, TSQ, mesh face and fighter palette formats
  ([prism_textures.py](../tools/prism_textures.py));
* a [pairing ledger](prism2/correspondences.tsv) of 139 rows, and
  [runtime tests](../docs/campaigns/prism/prism2-runtime.md) that still need the owner.

## Prism III — shared engine and platform seams

[Prism III](../docs/campaigns/prism/prism3.md) maps the whole N64 program
against the EXE and the eight overlays:

* one correspondence map ([prism_atlas.py](../tools/prism_atlas.py));
* paired runs of both stock bodies ([prism_pairs.py](../tools/prism_pairs.py));
* the [ledgers](prism3) and their controls
  ([prism_report.py](../tools/prism_report.py)). They cover every mapped N64
  routine, candidate platform seams, differing constants, byte-order views and
  overlay identity.

Earlier panels and ledgers are unchanged and serve as a check on the map.
