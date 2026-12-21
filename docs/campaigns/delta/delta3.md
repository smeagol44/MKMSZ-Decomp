# Operation Delta III: player dispatch completion

Research only. 80028F3C is **not matched** and no function, byte or
manifest row changes. Addresses are global N64 USA Rev. 0 unless a scope is
named. This continues [Operation Delta](delta-dispatch.md); the build side
is [Operation Delta II](https://github.com/smeagol44/MKMSZ-Decomp/pull/153)
(Duet, open when this was written).

## Result

1. **The trial is 4× closer and exactly the right length.** The C in
   [experiments/delta/player_dispatch.c](../../../experiments/delta/player_dispatch.c)
   now links to 8,480/8,480 bytes with **44 normalized instruction edits**,
   down from 167 (8,432 bytes) on the Delta I trial. Raw edits fell from 242
   to 95; most of the raw count is now one-word branch drift. The new
   [norm_diff.py](../../../tools/norm_diff.py) gives the normalized count. It
   drops internal branch target identities, so it is a target-agnostic search
   metric, not proof that the remaining control flow matches.
2. **The remaining 44 edits come from three GCC mechanisms, each traced to the
   2.7.2 source.** They are a copy that combine kept at the facing-flip test,
   the register order local-alloc picks for a call result compared with a
   constant, and the scheduling of one distance store. Each has a reproduction
   below. None was closed. The statement shape that causes them is still
   unknown.
3. **The 37 direct-offset selector stores all match the census.** The new
   [dispatch_alias.py](../../../tools/dispatch_alias.py) disassembles all
   202,871 code words of the ROM. Among stores with an immediate offset, it
   finds 37 that can reach `Controller+0x6DC`. All are `sh` at 0x6DC, and
   per source unit they match the direct census. Several scoped checks found
   nothing:
   * no store of another width overlaps the field;
   * no adder that forms +0x6D0..+0x6DD feeds a memory base;
   * no absolute pool address lands on a selector.

   This is positive evidence about the recognized forms only. It is **not** a
   complete writer set, and it does not establish a stale-state invariant. A
   register-computed pointer followed by `sh ...,0(ptr)`, a record copy or a
   changed map would not be seen (see [What is still open](#what-is-still-open)).
4. **Delta II is sufficient for placement.** Run on PR 153's head with this
   trial, the production path places the text at 80028F3C and the vector at
   8009FA18. It reports "placement ok", 2 slots exact, 23 shifted by one
   word and 0 unaligned, then exits 1 (code residue only). Admission is
   blocked by the 44 edits, not by the build.

The baseline is unchanged: 2,203 exact functions, 672,716 / 811,908 bytes
(82.86%), assembly, mixed and external SDK ROMs identical to the original.

## Reproduce

```sh
make                                  # listings for the census tools
python3 tools/label_dispatch.py "$ROM" experiments/delta/player_dispatch.c \
    --ld experiments/delta/links.ld --dir build/label_dispatch
python3 tools/norm_diff.py "$ROM" build/label_dispatch/trial.elf --hunks
python3 tools/dispatch_alias.py --rom "$ROM"
PYTHONPATH=tools python3 -m unittest tests/research/test_delta3.py
```

`dispatch_alias.py` gives the same counts with `make asm` listings (C functions
listed as instructions) and with `make mixed` listings (C functions as
`.incbin`): each store is classified once, as C when a manifest row owns it.
`norm_diff.py` exits 0 only on an exact, same-length match. `dispatch_alias.py`
exits 2 if a listing, symbol file or code range is missing and 1 if a check
fails.

## Source changes that closed edits

Measured with `norm_diff.py` after each step. Every change keeps behaviour:
the compiled code is the arbiter, and moved stores touch distinct objects.

| Edits | Change | Where |
|---:|---|---|
| 167 | Delta I trial | |
| 144 | Three changes together, individual steps not recorded: a ternary `ABS()` in the distance test, so the ROM's reloads of `g_player_controller` and the actor appear in each arm; a block-local controller pointer in the lunge arms (`{ Controller *k = CUR; ... }`), which local-alloc allocates separately; the distance store moved before the two counter resets at the loop exit (8002966C) | several |
| 114 | Direct `*CUR->input` reads in the held-mode step loops instead of a cached `in` (CSE still loads once, as the ROM does) | 8002AA30–8002AD60 |
| 53 | **Dead store `in = 0;` before `goto fall_loop`** (inferred, see below) | fall loop 8002AE80–8002AF70 |
| 44 | `lo = CUR->arg0;` (u16 local) before `CUR->action = 0x60B`, then `if (lo == 0x8000) controller_wait(16); else controller_wait(8);`. Reproduces the stock `lhu`/`andi` pair with the result in `a0`, and makes the length exact | slot 7 |

The intermediate trials were scratch files and are not committed. The
first row is the Delta I file in Git history and the last is the committed trial.

Offset-named fields `field678`, `field67C`, `field688` and `field6C0` replace
padding in `Controller` ([actors.h](../../../src/n64/include/actors.h)) so the trial needs no
pointer casts. The three existing users of `pad688` now use `field688`, and
`make verify` gives the same ROM hash. The types follow existing accesses (a word
compare at +0x688, a stream pointer at +0x67C). They are not recovered names.

## Mechanisms

### The fall-loop arm and the dead store

GCC's jump optimizer has an `if (foo) bar; else break;` transformation
([jump.c](https://github.com/decompals/mips-gcc-2.7.2/blob/master/jump.c)
near line 1800). After the first pass, it looks for a conditional jump to a
label used once, where the code before that label ends in a simple jump to
the next label and a second range ends in a jump followed by a barrier. It
then swaps the two ranges. In the fall loop this moves the `in & 0x1000`
arm after the loop, and cross-jumping then merges its velocity call with
`fall_left`. The ROM keeps the arm inline with its own `j 8002AF70`.

A store between the `in & 0x4000` block and `goto fall_loop` keeps the
skip label of that block in use during the first jump pass, so the pattern
doesn't match. Flow deletes the store as dead, so it emits no code. Any
store has the same effect (`in = 0;`, `in = *CUR->input;` and `t = 0;` all
gave 53 edits). The original statement is unknown. It may have been any
statement that became dead.
`tests/research/test_delta3.py` reproduces this with a 25-line fixture: without the
store the arm leaves the loop (`bne` and an out-of-line block). With it
the arm stays inline (`beq`) and no store is emitted.

### The facing-flip copy (10 edits)

At the `flip:` label the ROM tests `held` through a copy, `addu $v0,$s3,$0`
then `bne $v0`. Reorg copies that `addu` into the delay slots of the eight
`goto flip` branches. The trial tests `$s3` directly. Combine removes such a
copy whenever both instructions are in one block and the copy's register dies
at the branch
([combine.c](https://github.com/decompals/mips-gcc-2.7.2/blob/master/combine.c),
`can_combine_p`, `try_combine`). The ROM therefore needs either a block
boundary between the copy and the test, or a register combine could not
simplify.

* Testing `!(held & 1)` or `(unsigned char)held == 0` gives a separate
  `andi` with the right delay-slot shape (43 edits). Combine knows only that
  `held` fits in 16 bits, not in 1 or 8 bits, so it can't fold the mask.
  `unsigned short` casts fold away completely.
* An explicit copy whose label sits after it (`t = held; flip: if (t == 0 ...`),
  with `{ t = held; goto flip; }` at each goto site, gives exactly the stock
  instructions. However, it adds nine references to `held` inside loops.
  Global-alloc's priority, `floor_log2(refs) * refs / live_length`
  ([global.c](https://github.com/decompals/mips-gcc-2.7.2/blob/master/global.c)
  `allocno_compare`), then rises from 0.15 to 0.43, above the actor pointer's
  0.18. That gives `held` `$s2` and the actor `$s3`, the reverse of the ROM,
  for 99 edits. Delta I saw the same swap.

Inference: the original's copy can't come from nine source-level references
to `held`. It is more likely a single copy that combine could not delete.
Which statement shape does that is open.

### Call result against a constant (12 edits)

At 80029EF4, 8002A00C, 8002A240 and 8002A354 the ROM computes
`andi $v1,$v0,0xFFFF; addiu $v0,$0,0x4000; beq $v1,$v0`. The trial swaps
`$v0` and `$v1`. Local-alloc first gives a register to each quantity that has a
hard-register suggestion
([local-alloc.c](https://github.com/decompals/mips-gcc-2.7.2/blob/master/local-alloc.c)
line 1466, `qty_sugg_compare_1`). The masked value gets the suggestion `$v0`
because the call's `$v0` dies in the `andi` (`combine_regs`). The constant
has no suggestion and takes the next free register. For the ROM order, the
masked value must have had no `$v0` suggestion. One way is for the call
result to sit in a pseudo-register that is live outside the block.
`ARG0_HI(CUR) == 1` at 80029F0C already matches in the ROM order, because
its value comes from a load and has no suggestion. These forms did not change
the order:

* an int or u16 temporary;
* a `u16` return type;
* `& 0xFFFF`;
* a reversed compare.

### Distance store and lunge tails (22 edits)

* 80029504 and 8002966C–800296A4: the ROM's first distance store uses
  `bltzl` with the store after the join. At the loop exit it loads the
  controller, +0x67C and the stream early, places `move $a0,$s2` before the
  counter resets, and puts the `arg0` store in the delay slot of
  `jal 8002B1C0`. The trial computes the absolute value first. Its exit is
  cross-jumped with the stop path.
* 80029718/28: the order of the `lw 0x638` and `lhu` loads that feed the
  input test.
* 8002A688 and 8002AED8: `fall_left` schedules `move $a0,$s2` before the
  `lui`, so reorg steals the move into the branch delay slot. In the ROM the
  `lui` goes into the slot instead.

## Selector contracts

### Direct-offset stores at the selector

`dispatch_alias.py` takes every function range in `config/functions.tsv`
and every instruction in the `build/*.s` listings, then reads the words
from the ROM. That covers 202,871 words in the global region and eight
overlays. It matches instruction forms (opcode, width and immediate offset)
in listing order, not effective destinations:

| Check | Result |
|---|---|
| Stores of any width whose bytes can reach +0x6DC..+0x6DD (`sb sh sw sd swl swr sdl sdr swc1 sdc1 sc scd`; unaligned forms checked conservatively) | 37, all `sh` at 0x6DC |
| Those 37 matched to the direct census (by count per source unit, and by address for assembly) | 34 in 25 C units for 35 C sites (`segment_wp_80053a98` compiles its two stores, 0x14 and 0x15, into one), plus the 3 assembly stores at 80028F94, Earth 802EF684 and Fortress 802EED58. No unit has more stores than census sites |
| `addiu/addi/daddiu/ori` forming +0x6D0..+0x6DD | 3, all Fortress `fortress_run_three_encounters` (802EFF5C, 802EFFA8, 802F0004), adding 0x6D6 to a coordinate loaded by `lh`, then compared with `slt`. None is used as a load or store base |
| Absolute addresses inside the controller pool (800EED80, 65 records × 0x720) | 2, the links written by `controller_pool_init` at offset 0 |
| Immediates equal to the record stride 0x720 | 3, in the stage-start functions 8000E0E0, 8000E800 and 80011070. Each is stored to the stack word at `0x18($sp)`, which the next instruction pair overwrites with 0x118. None addresses the pool |
| `&...request` or literal 0x6DC/0x6DD in `src/*.c` | none |

Every recognized direct-offset store writes a constant 0–22, `map[id]` from
input history or 0. The direct census already showed that every reachable
map entry is below 25. The scan doesn't follow register values, so it can't
rule out a store through a pointer computed at run time, a block copy over a
record or a write to a map. The 37 stores are the recognized writers, not a
proven complete set.

### Replacement and restart

`controller_clone_alloc` writes 0 to every new record, and
`fighter_start_dispatch` writes 0 before its resume. Together with the
recognized stores, this supports a **conditional reading**, not an
invariant: *if* the recognized stores were the only writers, every value
written to a record's +0x6DC would be in 0–24, whichever record a write
lands in. Under that condition a stale or replaced `g_player_controller`
would affect which record receives a request, not whether the unguarded
jump stays inside the vector. The condition itself is unproven.

Nine of the 39 references to 80028F3C re-enter the dispatcher without
writing the selector in the same function. Each inherits whatever the
record holds. A same-function store is a textual test; its absence
doesn't establish what value the record carries at run time.


| Site | Function | Source |
|---|---|---|
| 8006F0C0 | 8006EEEC | [bridge_encounter_attacks.c](../../../src/n64/resident/unclassified/8006/bridge_encounter_attacks.c) |
| bridge 802F119C | 802F0E84 | [bridge_ranged.c](../../../src/n64/overlays/bridge/bridge_ranged.c) |
| fire 802EE790, 802EE91C | `fire_dispatch_trigger_event` | [fire_event.c](../../../src/n64/overlays/fire/fire_event.c) |
| fire 802EFD78, 802EFF70, 802F00E4, 802F0258 | 802EFB68 | [fire_contact.c](../../../src/n64/overlays/fire/fire_contact.c) |
| wind 802EDC38 | 802EDA98 | [wind_wp_802eda98.c](../../../src/n64/overlays/wind/wind_wp_802eda98.c) |

Under the conditional reading, the inherited value would be 0, left by the
dispatcher's own clear, or a request still pending from an in-range producer.
That has not been observed. A request
pending on one of these paths would run on re-entry if the gate is clear and
held mode is off. That is stock behaviour, and the match preserves it. No run
has observed such a case.

### What is still open

* **Run-time addresses.** A register-computed pointer followed by
  `sh ...,0(ptr)`, a record address plus a computed offset, block copies
  and DMA into the pool are invisible to a scan of immediates. The pool is resident (800EED80–8010C120), below the overlay
  window at 802ECE30. No transfer into it is known, but none was traced.
* **Stack overflow.** Controller stacks grow down from +0x628 (+0x620 after a
  restart). Reaching the previous record's selector needs 0x66C bytes
  below the stack top, and the record's own header would be overwritten first.
  No bound on process stack depth has been established. This is a
  hypothesis to test, not a finding.
* **Maps changed at run time.** The six maps are resident `.data`. No stores
  to them were looked for here.
* **Runtime confirmation.** As in Delta I, a watch on +0x6DC and both map
  pointers in a running image across replacement and restart would test the
  conditional reading. No emulator core is available in this
  container.

## Delta II assessment

PR 153 adds `config/label_vectors.tsv`, `tools/label_vectors.py`, and the
`gcc_data`/`native` routing that accepts `.data` only for cataloged label
units. With PR 153's head and this branch's `actors.h`, both
`label_dispatch.py` and `workbench.py check global 80028F3C 8002B05C` accept
this trial. They report placement ok, length 8480/8480, 95 raw edits and slots
2 exact / 23 shifted / 0 unaligned, and exit 1 (code residue). The 23 shifted
slots are explained by the one-word drift between 80029504 and 8002A688, so
they will align once the text matches.

For production, once the text matches, the remaining steps are:

1. a source unit holding 80028F3C and its vector;
2. the manifest row;
3. the usual census and verification steps.

The rule needs nothing more. This branch doesn't touch PR 153's files
(`label_dispatch.py`, `workbench.py`, `native.py`, `gcc_data.py`, `build.py`,
`Makefile`, `delta-dispatch.md`). Either order of merging works.

## Production admission

Not admissible. The text is 44 edits from exact. Promotion also stays
conditional on the remaining selector evidence, not on byte identity alone:
computed and copied writes, map changes and the value inherited at the nine
re-entries listed above.

## Next steps

1. **Flip copy.** Find a single statement form that leaves `t = held` and the
   test in different blocks without adding references. Candidates are a label
   that only jump threading removes, or a `do { } while` head at `flip`.
   Decision criterion: the copies appear and `$s2`/`$s3` stay as in the ROM
   (44 to 34 edits).
2. **Call-result order.** Make the `func_8002B948` result live outside its
   block, for example a variable read again on a later path. The ROM order
   at the four sites is the criterion.
3. **Distance exit.** `tools/order_search.py` over the exit block, with the
   `jal 8002B1C0` delay-slot store as the target.
4. **Runtime watch** of +0x6DC across controller replacement and restart,
   once a core is available.

## Provenance

* Stock instructions, the vector and maps come from the N64 ROM through the
  layout tools. No ROM data is committed.
* GCC behaviour was read from the decompals mips-gcc-2.7.2 sources (jump.c,
  combine.c, local-alloc.c, global.c), matched against `cc1 -dc -dS -dl -dg`
  dumps of the trial. Source line numbers refer to that tree.
* The dead store and the `lo` local are inferred from compiler behaviour.
  They are not recovered from the original source. Field names are offset
  names.
* The PS1 version was not used in this round.
