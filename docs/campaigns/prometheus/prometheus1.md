# Prometheus I — native engine liberation

Prometheus I replaces hand-written bridges with an automatic path from the
matching C to native code. A build-time lifter translates 908 recovered
functions into host C that works directly on the guest's memory. In the
Sigma V Temple playthrough 222 of them run natively, the interpreter
fetches 86.2% fewer MIPS instructions than without recovered C, and every
one of 814,720 compared calls matched the original instructions.

Measured with `tools/temple_execution.py` (method `temple-v2`, a superset of
PR #185's `temple-v1`) at 3236712. The `temple-v1` receipt at 438c5f8 was
reproduced exactly at 5659436 before any change.

## Result

| Temple tape, 4,461 steps | Before (v1, hand bridge) | After (v2, bridge and lifted C) |
|---|---:|---:|
| Interpreter instruction fetches | 430,406,557 | 59,469,517 |
| Fetches avoided against interpreter-only (432,305,327) | 0.44% | 86.24% |
| Fetches inside matched C ranges | 424,548,183 | 53,580,811 |
| Interpreted entries at matched starts | 4,292,132 | 105,491 |
| Distinct functions running as recovered C | 22 | 244 (22 bridge, 222 lifted) |
| Native calls (bridge dispatches, lifted entries including C-to-C) | 279,035 | 4,465,676 |
| Lifted calls compared with the original instructions | — | 814,720, 0 differences |

All runs print identical per-step samples. The five functions that held
59.27% of the remaining workload now run entirely as recovered C:

| Function | Fetches before | Fetches after | Native calls |
|---|---:|---:|---:|
| `transform_multiply_rotation` | 87,135,602 | 0 | 251,837 |
| `transform_current_point` | 59,628,595 | 0 | 917,363 |
| `transform_install_rotation` | 48,398,564 | 0 | 154,628 |
| `view_project_packed_point` | 36,825,052 | 0 | 836,933 |
| `actor_draw_vertical_strip` | 23,105,130 | 0 | 4,356 |

On the development machine the headless 4,461-step trace took 0.61 s with
lifting and 2.37 s with `AURORA_LIFT=off` (best of five). That is an
indication only, not a benchmark: rendering and mixing are excluded.

## Method

The [lifter](../../../byward/lift/README.md) preprocesses each unit,
parses it with pycparser and lowers every matched global and Temple
function it can prove it handles. Lifted code keeps O32 layout and guest
addresses, uses the stage's checked big-endian accessors, places
address-taken locals in a guest stack frame and calls anything not lifted
through the interpreter with the O32 convention. Generated code is never
committed. GCC and Clang preprocessing give byte-identical output.

The stage binds a lifted function only when no other hook lies in its range.
Native-to-native calls check the same state at run time and fall back to the
interpreter, so any function can be returned to the interpreter with
`AURORA_LIFT_EXCLUDE` for bisecting. The hand bridge in `bridge.c` is
unchanged and still serves its 22 functions.

Behavior rules that matter for fidelity are copied from the original
compilers: wrapping integer arithmetic, `sllv` shift masking, division traps,
`trunc.w` range traps, GCC's unsigned conversions, C89 literal types, GCC's
unsigned enum types, plain `char` signedness per compiler, big-endian bit
fields and calls evaluated before the rest of an expression. Functions whose
evaluation order cannot be fixed this way are not lifted.

## Verification

| Check | Result |
|---|---|
| `lift_compare` with `AURORA_LIFT_VERIFY=strict`, default route and selectors 1–5 | 814,720 + 361,614 compared calls, 0 differences |
| `stage_trace`, default route and selectors 1–5, lifting on and off | identical |
| `stage_paths` (16 alternate input paths), on and off | identical |
| `temple_live` at four presentation rates | exit 4,381, digest `2c02fb00` |
| `aurora --temple --verify` | digest `b1087c80`, identical to `AURORA_LIFT=off` |
| `aurora --solo --verify`, `--duel --verify` | identical to `AURORA_LIFT=off` (player engine, unaffected) |
| `tools/temple_execution.py` (three runs, identical samples) | receipt at 3236712 |
| CTest, GCC and Clang Release builds, `-DAURORA_LIFT=ON` | 12/12 including `lift_fixture` with its negative controls |
| Clang build, trace and comparison | identical to GCC |

The comparison mode is the main evidence. For each lifted call entered from
the interpreter it runs the native code with a byte journal, undoes it, runs
the original instructions with all lifted code disabled and compares every
written byte outside the dead stack, the return and callee-saved registers,
the stage state and host flags, file loads, the sound random state and every
field of every sound event. Native callees are covered inside their caller's
comparison. Media-free negative controls show that an extra non-stack write,
a changed sound parameter and a write next to the sound constructors' stack
are each reported (review of the first revision).

Not run here: the windowed `--replay` (no display or GPU in this
environment), the Sigma V lab comparison `native/tests/temple_run.py` (its
emulator dependency is not installed here; the hybrid traces are
byte-identical to the interpreter traces that it checks), Windows (CI builds
it with ClangCL) and the owner's device checklist.

## What remains interpreted

Of the 59.5 million remaining fetches, 53.6 million are in matched C. They
fall into four groups:

| Reason | Functions | Fetches | Share |
|---|---:|---:|---:|
| Source reads a stale register or stack slot (`asm` output) | 9 | 24,468,767 | 41.1% |
| Scheduler and context switches | 33 | 15,259,998 | 25.7% |
| Process bodies that wait (`controller_wait` and callers) | 145 | 10,543,309 | 17.7% |
| Indirect call to an unknown target (and callers) | 34 | 2,596,798 | 4.4% |
| Evaluation order not fixed, parser gap, inside the sound boundary | 15 | 711,939 | 1.2% |

The largest single items are `actor_update_and_draw_list` (14.5M, the matching
C keeps a stale stack word across its loop), `controller_dispatch` (14.2M, the
scheduler), `gameplay_hud` (6.9M, reads the incoming `$fp`) and two Temple
processes. The recovered C of the first group deliberately depends on
whatever the original left in a register or on the stack, which lifted code
cannot reproduce. They stay on the interpreter by rule.

## For Aurora V

- **Stage progression.** The lifter currently admits the global bank and the
  Temple overlay, gated by `temple_loaded`. When the stage machine loads other
  overlays, extend the scope list in `lift.py` and replace the boolean with
  the loaded bank's identity in `LiftEntry` and `lift_live`. Run
  `lift_compare` with `AURORA_LIFT_VERIFY=strict` on every new tape; it needs
  no expectations of its own.
- **Native processes.** Scheduler and waiting process bodies are 43.4% of the
  remaining work. Running them natively needs a host stack per process
  (fibres or `ucontext`) that the scheduler's context assembly switches
  between. That is the next lever and a separate design decision.
- **Stale-state functions.** Their native execution needs either a proof that
  the stale value is never used on reachable paths or an explicit native
  variant, checked with the comparison mode. Neither should edit the matching
  C.
- **Indirect calls.** A transactional fallback (journal, abort on an unsafe
  target, rerun on the interpreter) would admit the remaining 4.4%.
- **Rendering.** Lifted functions include the transform and projection
  helpers that Aurora's renderer work depends on. Nothing in the renderer
  changed.

## Files

- [native/lift/lift.py](../../../byward/lift/lift.py), [README](../../../byward/lift/README.md) — the lifter
- [native/temple/lift.c](../../../byward/execution/lift.c), [lift_runtime.h](../../../byward/include/byward/lift.h) — binding, interpreter calls, comparison mode
- [native/tests/lift_fixture/](../../../byward/tests/lift_fixture/) and [lift_fixture.c](../../../byward/tests/lift.c) — media-free test
- [native/tests/lift_compare.c](../../../absolute-zero/tests/lift_compare.c) — private comparison driver
- [tools/temple_execution.py](../../../tools/temple_execution.py), [receipt](../../../tracker/records/temple-execution.json) — measurement

No production matching source, manifest or research record changed.
