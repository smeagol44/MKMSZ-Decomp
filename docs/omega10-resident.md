# Two resident contracts

## Save listing at 800786C0

[Task 11](task11.md) left the label register unresolved. Both callers
pass four vectors at sp+20, +40, +60 and +80. The load screen sets s3
to 1 at 8007830C before the call at 800785D8. The erase screen forms
800B22DC in s3 at 8007A0AC–B0 before 8007A2A0. These are ordinary
callee-saved registers through intervening calls. Neither value is
evidence of an intentional default string.

The [writer](../src/stage_save.c) selects labels for 1, 3, 4, 2, 5, 8
and 9. The [list](../src/save_list.c) replaces s3 on exactly those
stages. An unknown stage forwards the preceding label, or the incoming
bits on the first row. The empty output captures s3 once. Keeping the
slot vector in s6 as an input orders the prologue together with the
memory clobber. Without that input the move from a3 slips past the saves.
The switch at 800787A8 also reproduces the nine separately checked
vector words at 800AECF8. The 856 bytes exclude them.

A first malformed record can thus pass address 1 to the formatter.
We preserve the argument. We have no evidence that the formatter
can safely use it or that the normal writer produces this case.
The [probe](../tools/trace_save_stride.py) starts with the actual
argument setup and call on each screen, seeding s3 with those values.
It intercepts formatting before dereferencing the label and supplies
distinct widths at the text call. It checks all four arrays including
their unused tails, both columns, the counter remainder, the retained
label, stack, s3 and return count. It covers empty and full lists,
duplicate sequences, excluded endpoints and unknown stages.

Despite the old field name, a nonzero flag at 800B9BE4 makes a slot
**available**. The [first-free search](../src/segment_wp_80079f04.c)
returns the first such index or -1. Creation clears the flag, the
[erase screen](../src/pad_menus.c) writes one, and the list considers
only zero flags. Record order uses the saved global sequence. Equal
sequences collapse to the first physical slot. The displayed suffix
comes from a separate per-stage counter.

## Stride at 8002EBE0

This closes the second [projection lead](omega8-projection.md). A
post-return start alone was insufficient. On both machines the previous
body returns immediately before the prologue, the saved registers and
frame balance at the final return, and an independent call sequence
lies between them. The N64 span ends at the called 8002EC78. PS1 spans
80040A5C–80040AE8, exclusive. It branches on kind where the N64
compiler builds a mask. Reusing v0 first for the actor and then for
the mask, with a tied positive-speed operand, recovers the extra saved
temporary and all 152 bytes. No known N64 caller or original name.

The paired synthetic probe intercepts stream selection (N64 8002FE54,
PS1 80041D78) and period setup (80031724, 80043958). It changes the
actor pointer on the second call. Five kinds and four flag patterns
then check the real setters (8002B1EC, 8003CDA0) at +14 and +58. Kind
comes from the first actor, sign and destination from the second.
This tests a reload, without assuming that setup normally changes actors.
No PS1 load timing or full game runtime is modeled.

```sh
python3 tools/trace_save_stride.py "$ROM" "$PS1_ZIP"
python3 tools/trial.py "$ROM" actor_stride save_list stage_save pad_menus save_panels \
    segment_wp_80001934 save_write segment_wp_80001d08 save_read segment_wp_80001ed8 segment_wp_80079f04
```
