# Task 14 — PS1-assisted reconstruction of global 80025ED4

> **Superseded on 2026-12-22.** [Sigma IV](../sigma/sigma4.md#floor-contact-80025ed4)
> matched the function. The source is
> [floor_contact.c](../../../src/n64/resident/combat/floor_contact.c). This page
> and its experiment stay as the record of the earlier attempt.

Baseline `fa926c7` (main after #65). Single worker, no subagents.

**Result: research reconstruction, not a match.** No function is promoted and
the matching count and matched bytes are unchanged. The draft in
[experiments/task14](../../../experiments/task14/global_80025ED4.c) has the exact
length (3,228 bytes) and differs from the stock code in 81 of 807 words
(82 workbench edits). The asm, mixed and SDK builds still produce the stock ROM
(`9c18254a…`), and `make test` passes (135 tests).

## Ownership

80025ED4 (3,228 bytes, end 80026B70) was unmatched on `fa926c7`, had no open
PR, and appeared only in the old Task 8B W2 ownership list without a result.
This PR records the claim. Neither Sol's allocator, clone and sound-message
contracts nor any Duet or Astra target was touched.

## Correspondence with PS1 80035C4C

[Task 3](../../../ps1/task3/README.md) proposed resident 80035C4C as a structural lead
(shape .8786, branch order .9412, 11 direct calls on each side). The local
query (`psx_analysis.py query resident 0x80035C4C`) gave a complete decompile.
The following agree independently with the N64 code:

| Observation | N64 80025ED4 | PS1 80035C4C |
|---|---|---|
| Frame size | 0xD8 | 0xD8 |
| Arguments | floor record, actor, controller, index | same order, four inferred |
| Early exit | phase < 0 or (+0x6B0 and `stage_id`): floor 0x7D0000, +0xE8 = 0 | same with PS1 controller offsets (+0x3B0, +0x3B4) |
| Margin selector | byte +0x97 == 0x77 → +0xB4 | `(char)p[0x25] == 'w'` → `p[0x2d]` |
| Three 0x300-mask pushes | sqrt / normalize calls 80071498 / 80070934 | `SquareRoot0` / `VectorNormal` (PsyQ signatures) |
| Vector locals | four 16-byte slots at sp+0x10..0x4F | two `VECTOR` plus two position triples |
| Edge selection, re-attach, player hand-over | 0x308, 0x50A action tests, `install_action(c, 80025E48)` | 0x308, 0x50A, `FUN_80045454(c, 80035BC0)` |

The PS1 names are PsyQ library signatures in the PS1 image. They are recorded
as a hint that N64 80071498 and 80070934 compute a square root and a vector
normalisation; this PR does not rename the N64 functions. The N64 controller
and actor offsets were taken from the N64 code, not from PS1 (PS1 controller
fields are 0x300 lower). The caller (80024D80, loop over `D_800C2568` with a
0xB8 stride) is the same table read by `func_80027D50`.

What the PS1 output contributed, beyond what the N64 m2c draft gave:

* the `if/else-if` form of the two horizontal limits (the third arm repeats the
  first and is folded back by cross-jumping and jump threading);
* explicit two-arm absolute differences in the vertical test, which is
  compiled as a value, not as `ABS_EXPR`;
* the nested `delta.y > 0` tail with a separate final `return 0`;
* the operand order of `(a->field3C >> 8) <= y - margin`.

## Compiler facts found

* The routine needs `-g` (a debug unit). Line notes make gas reset its hazard
  state, so a `nop` appears between `subu` and `mult` only where the original
  had a statement boundary. That fixed the three sqrt blocks.
* Store order of `a = b = v` chains: `a->field40 = a->z = v` emits +0x34 then
  +0x40.
* `if (e > 0) { if (e != i) return 0; } else if (~e != i) return 0;` gives the
  stock duplicated compare; the ternary form is merged into one.

## Remaining differences (precise blockers)

1. **Edge snap branch (fieldE8 < 0), about 30 edits.** The stock code keeps
   the actor stores in source order (+0x2C, +0x38, +0xDC, +0xE8, +0x10, +0x18,
   +0xB0, +0xAE, +0xAC, +0x34, +0x40, +0x30, +0x3C); PS1 80035C4C has exactly
   the same sequence. Our build hoists the +0xE8 and +0xAC stores above the
   +0x2C chain. Statement reordering, temporaries and `-fno-schedule-insns`
   did not reproduce it.
2. **Distance temporaries, about 20 edits.** Stock keeps the sqrt result in s0
   and the two horizontal edge distances in a0. Using a separate variable for
   the edge distance gives the right a0 but lets the floor pointer win s0
   (174 edits), so the draft reuses `dist`.
3. **Vertical tolerance test, about 12 edits.** Stock computes `depth + 16`
   once before the branch and has a `slt` in each arm. With a plain variable,
   GCC folds the two compares back into one.
4. Small schedule differences in the landing branch and the tail
   (`sll` placement, +0x10/+0x18 store pair).

A 10-minute decomp-permuter run (randomisation, -j4) only found the operand
swap in the tail (score 2875 → 2550). Work stopped there because the
remaining allowance was low.

## Reproduce

```sh
python3 tools/workbench.py check global 80025ED4 80026B70 \
    experiments/task14/global_80025ED4.c --debug --ld experiments/task14/links.ld --diff
# PS1 lead (private workspace, see ps1/ghidra/README.md)
python ps1/ghidra/psx_analysis.py --work "$WORK" query resident 0x80035C4C
```

`src/n64/include/actors.h` gains three named fields used by the draft (actor +0xAC and
+0xB0 halfwords, controller +0x668 and +0x66C words) carved out of existing
padding. Struct sizes are asserted unchanged and every maintained match still
builds byte-identically.

## Convergence

| Step | Edits |
|---|---:|
| Typed from the m2c draft | 401 |
| PS1-guided limits, nesting and frame | 304 |
| Two-arm vertical test | 220 |
| `-g` statement boundaries, E8 compare | 139 |
| Limit `else if` chain | 113 |
| Prologue order, temporaries, permuter swap | 82 |

Elapsed about 35 minutes of single-worker wall time (00:50–01:25 UTC).
