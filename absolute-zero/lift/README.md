# MKMSZ rules for the lifter

What [Byward's lifter](../../byward/lift/README.md) has to know about this
game beyond its matching C. That page explains how lifted code behaves and
what the columns of each table mean.

| File | Contents |
|---|---|
| [game.tsv](game.tsv) | file IDs of the eight overlays, and the thread switches at `8007CA64`–`8007CBD0` |
| [pauses.tsv](pauses.tsv) | where the frame loop hands the step back |
| [leftovers.tsv](leftovers.tsv) | reads of a register or stack word that nobody set |
| [layouts.tsv](layouts.tsv) | where the original keeps what, one row per function |
| [held.tsv](held.tsv) | functions that a comparison faulted |
| [assembly.tsv](assembly.tsv) | C equivalents of hand-written routines |

[Prometheus I](../../docs/campaigns/prometheus/prometheus1.md) introduced
lifting, [Aurora V](../../docs/campaigns/aurora/aurora5.md) took it across the
campaign, [Prometheus II](../../docs/campaigns/prometheus/prometheus2.md) put
the guest's threads on host stacks and
[Prometheus III](../../docs/campaigns/prometheus/prometheus3.md) added the
exact layouts, so that process bodies run natively too.

At present 14 of 2,374 functions are not lifted: two WESS functions with a
static local the lifter can't place, four that return a structure, one
variadic function, one that passes too few arguments, three controller probes
that read words the table has no place for, and three that
[lift_holds.tsv](../../config/lift_holds.tsv) names. 43 functions have a local
that the lifter can't prove assigned. No run so far has read one. Three can end
without a return statement: two pass on the constant of their last comparison,
and their callers act on it. The words in `leftovers.tsv` that come from another
thread all lie within 176 bytes of the end of a thread's stack.

`assembly.tsv` covers `sqrtf` and the four 64-bit division entries.
`lift_compare "$ROM" --assembly` compares them over two million operands.

## Where the rows come from

[derive/derive.py](derive/derive.py) makes the table from the owner's image:

```sh
python3 absolute-zero/lift/derive/derive.py "$ROM" /tmp/layouts --build build/absolute-zero/linux-gcc
python3 absolute-zero/lift/derive/derive.py "$ROM" /tmp/layouts --build build/absolute-zero/linux-gcc --check 7
```

It runs the original instructions of every function beside a native build
that reports each point, on generated state ([generate.c](derive/generate.c))
and during play ([play.c](derive/play.c)). [infer.py](derive/infer.py) looks
for rules under which every register and stack word agrees at every call. It
learns from one seed's runs, replays the rules on the runs of four more seeds
and of the play, adds the runs that refute them, and learns again until no run
does. Where that gives a row, the function runs once more with its locals in
the original's places. Code that reads a stack word which nobody set takes the
original's path only then. The rows state relations that hold for all runs.
They contain no recorded game values.

No rule covers what the original writes to its frame through a pointer, as into
an array. There the derivation compares the frame itself with the native slots.
A word that differs, or that no slot holds, becomes `loose`, so the function is
interpreted wherever a later thread reads that word.

A local that [leftovers.tsv](leftovers.tsv) puts in the original's own place needs no
rule: native code writes that word itself, and a rule would write it twice.
The build names such a row and leaves the function without a layout.

A call is not compared if nothing can show the difference: a callee that has
no frame, touches no saved register and calls nothing hides what those
registers hold meanwhile.

That is evidence and not a proof. Four things limit what can go wrong:

- A function whose rules miss anything gets no row.
- A rule prefers values that must exist where it applies. A value from a
  branch that may be skipped is a last resort.
- A place that no log reached carries the rule `? ?`. When play gets there
  inside a guest thread, it is an [unproven place](../../byward/lift/README.md#unproven-places).
- `--check` compares every row on state from another seed, and `lockstep`
  compares whole routes. `--refine 101-110` checks ten seeds one after the
  other and learns every row that fails again, with the runs that refuted it.
  A function that keeps failing is [held](../../byward/lift/README.md#held-functions) until a change
  explains the difference.

`--results SEED` leaves the rows out and compares what each function does. The
functions it still names were opened one by one. None is a fault in the
native code:

| Cause in the generated state or the comparison | Functions |
|---|---|
| Native code divides 64-bit numbers in place and doesn't call the division routine | `__ull_rem`, `__ull_div`, `__ll_rem`, `__ll_div`, `__ull_divremi`, `__ll_mod`, `func_800980A0`, `func_80098150`, `func_80098210`, `wess_compute_track_step` |
| The host serves the call in play, or pauses there | `return_to_title_menu`, `game_frame_loop` |
| The function calls itself, or an invented pointer makes it do so, and the generator ends the native run there | `animation_advance`, `bridge_boss_choose_attack`, `alResampleParam` |
| An invented pointer is odd. The original reads one byte of the halfword that C reads | `combo_run` |
| It reads a stack word that nobody set, and here the two frames differ. Rows give such a word the original's place | `options_controller_page`, `menu_cursor_process` |
| An invented size or index runs past a local buffer | `note_manager_run`, `note_draw_list`, `save_draw_list` |
| An invented result is not what the callee can return | `test_arena_create_opponent` |
| Objects overlap, and the compilers order their accesses differently | `draw_emit_textured_quad`, `draw_emit_untextured_quad`, `draw_emit_texture_rect`, `pickup_manager`, `audio_build_task`, `encounter_pose_step_forward` |
| A stack address is used as a number | `special_polar_blast`, `water_draw_spiral` |
| The result is a NaN, and only its payload differs | `_doModFunc` |

[paired.py](derive/paired.py) runs `lockstep` on 116 routes at once, or on more
generated ones with `--seeds`. With `--culprits` it replays each difference and
names the function that owns the word. The summary also lists every recovered
function that the interpreter had to run in the native machine.

## Unproven places

[Play goes on](../../byward/lift/README.md#unproven-places) at a place where
nobody has shown what the original would leave. `--replay`, `--verify` and
`--tour` of the campaign and of Temple go on to their end and then fail.
`lockstep` ends there.

## Paired machines

A [compared call](../../byward/lift/README.md#comparison-mode) runs twice in one
machine, which leaves out whatever waits. [lockstep](../tests/lockstep.c) runs the original
instructions in one machine and native code in another, with nothing passed
between them. After every step it requires:

- equal memory, except the words listed below;
- equal stage state, loaded files and sound random state;
- equal `$s0`–`$s7` and `$fp` in all 65 thread records,
  and equal stack words where new threads read leftovers;
- a partner for every read of a word that nobody set, with the same value if
  that value is used.

Not compared, because their contents belong to a compiler:

| Range | Contents |
|---|---|
| `807A0000` and up | stacks of the frame loop, host calls and sound constructors |
| `802E71F8`, 48 bytes | the scheduler's saved context |
| `800EED80` + n × `720`, bytes `8`–`628`, n < 65 | each thread's saved context and stack, apart from the words above |
| any pair of words that both point into the same thread's stack, or both into the first range | a local that the two compilers placed differently |

`--stage=N --retry=N` picks a start and `--seed=N` plays generated input.
`--oracle` passes the first machine's leftover
words to the second. That helps to find a cause and proves nothing about
play, so results with it must say so.

[lift_compare](../tests/lift_compare.c) runs the Temple tape with
`BYWARD_LIFT_VERIFY` and prints the
counts per function. Append `--campaign` for the 37,376-step reference
route. It needs the owner's image and prints no game data.

The `bridge` test needs no media and checks the real table on synthetic memory:
every Temple entry declines while that overlay is not loaded, and a resident
binding beyond index 32 runs. The rest is private: the
[campaign](../README.md#campaign-private-regression) and
[Temple](../README.md#temple-private-regression) checks.
