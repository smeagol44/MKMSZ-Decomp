# Lifted recovered C

`lift.py` turns the matching N64 C under `src/n64` into host C that runs
inside the campaign stage machine (`native/temple`) in place of the
interpreter. It reads the sources and never edits them. The output,
`lifted.c`, exists only in the build tree.

[Prometheus I](../../docs/campaigns/prometheus/prometheus1.md) introduced it.
[Aurora V](../../docs/campaigns/aurora/aurora5.md) extends it across the
campaign and measures an independent workload.
[Prometheus II](../../docs/campaigns/prometheus/prometheus2.md) runs the
guest's threads on host stacks, which admits every function that waits.

## How lifted code behaves

Lifted code keeps the original program's memory and calling convention, so
lifted and interpreted functions can call each other freely.

- **Memory.** Every object keeps its O32 layout and its guest address.
  Pointers are 32-bit guest words. Loads and stores use the stage's checked
  big-endian accessors (`word_at`, `put32`, …), so an invalid address stops
  the run exactly as it does in the interpreter.
- **Layout.** The lifter computes O32 sizes, alignment (eight for doubles and
  64-bit integers), unions and big-endian bit fields itself. `sizeof` is
  always the target size. A layout assertion in the source
  (`typedef char check[cond ? 1 : -1]`) that fails under this model rejects
  the whole unit.
- **Locals.** Scalar locals whose address is never taken are host variables.
  Arrays, structures and address-taken locals live in a frame below the guest
  stack pointer, and the stack pointer is lowered for the duration of the
  call, as it is in the original.
- **Calls.** A lifted callee that is live is called directly. Anything else
  (an interpreted function, an assembly routine, a function pointer) is
  entered through `lift_call` with O32 argument registers, stack arguments,
  `$f12`/`$f14` and the return sentinel, and the interpreter runs it.
  Unit-local helpers with no entry of their own (inlined by GCC) run only
  inside their callers.
- **Arithmetic.** Integer types map to fixed-width host types. Generated
  code is compiled with wrapping signed arithmetic and without float
  contraction. Variable shift counts use the low five bits, like `sllv`.
  Division by zero and the one overflowing quotient stop the run, like
  GCC's `break 7` and `break 6`. Float to integer conversions stop outside
  the range `trunc.w` accepts, as the interpreter does. Unsigned to float
  conversions go through double, as GCC 2.7.2 expands them. Plain `char` is
  signed for GCC units and unsigned for IDO units.
- **Order.** Calls inside an expression are evaluated first, left to right,
  before the rest of the expression; a call on the right of an assignment
  runs before the destination address is computed (GCC's `preexpand_calls`
  and `expand_assignment`). Operands and arguments with side effects are
  evaluated from left to right, as GCC 2.7.2 does.
- **Threads.** A function that may switch threads (it reaches the context
  assembly at `8007CA64`–`8007CBD0`, directly, through a callee or through an
  unknown pointer) is marked `waits`. It binds only when each guest thread
  has a [host stack](../temple/context.h). The guest's 12-word record stays
  the authority on what runs next. Its stack resumes only if the record is
  still exactly what that stack left there. A record that the game rewrote
  starts again at its own entry.
- **Pauses.** [pauses.tsv](pauses.tsv) lists the points where the frame loop
  hands the step back to the host. An empty loop on memory that no table row
  explains fails instead of hanging.

## Words that nobody set

Some originals read a register or stack word before writing it. The value
is whatever the compiler, a caller or an earlier thread left there. Host C
would read an undefined local, so each case needs a rule in
[leftovers.tsv](leftovers.tsv):

| Place | Meaning |
|---|---|
| `$17` | the variable lives in this register and starts with its value |
| `sp-52` | it lives in this stack word, below the stack pointer at entry |
| `>$16` | write every assignment to this register too, because later code reads it there |
| `asm` | the source's own `asm` output names the register |
| `dead` | no path uses the value |

A row's `value` replaces what the place holds. It is used where an unrelated
earlier thread left the word, which native frames cannot reproduce, and is
what the original held in the reference campaign. The lifter finds
candidates with a flow analysis of each function. A local that may be read
unassigned and has no row gets a flag. Such a read is counted, returns zero
and stops strict comparison. The campaign has none.

## Hand-written assembly

[assembly.tsv](assembly.tsv) binds C equivalents of routines that were never
C: `sqrtf` and the four 64-bit division entries. They are lifted, bound and
compared like recovered functions and earn no matching credit.
`lift_compare "$ROM" --assembly` compares them over two million operands.

## What stays on the interpreter

The report (`lift-report.tsv` in the build tree) gives every function's
result. At present 34 of 2,284 are not lifted: 30 WESS functions with static
locals, whose guest addresses the source does not give, one variadic
function and three controller probes that read words the table has no place
for. All sit behind host services. Original code without recovered C is also
interpreted.

At run time the stage binds a lifted function only if no hook that applies
to its overlay lies inside its range. A host service at its first
instruction keeps the first say, and the lifted code runs when the service
declines. An immutable table contains all eight overlays. A PC hook requests
a lookup. The loaded file ID selects the entry on every dispatch, including
when two overlays have functions at precisely the same address. Calls
from other lifted code check the same state and fall back to the interpreter.

## Controls

| Variable | Effect |
|---|---|
| `AURORA_LIFT=off` | Bind nothing. Every function is interpreted. |
| `AURORA_THREADS=off` | Interpret the original context switches. Functions that wait are then interpreted too. |
| `AURORA_LIFT_EXCLUDE=a,b` | Keep the named functions interpreted (for bisecting). |
| `AURORA_LIFT_VERIFY=1` | Compare lifted calls with the original instructions (below). |
| `AURORA_LIFT_VERIFY=strict` | As above, and stop at the first difference. |

CMake option `AURORA_LIFT` is `AUTO` (lift when `pycparser` and a GCC or
Clang driver are available), `ON` (require them) or `OFF` (empty table, no
Python needed). Install the parser with
`python3 -m pip install -r native/lift/requirements.txt`. With clang-cl the
build preprocesses with the `clang` next to it; GCC and Clang preprocessing
produce identical output.

## Comparison mode

With `AURORA_LIFT_VERIFY`, every outermost lifted call runs twice. The native run executes with a byte journal. Its writes are
undone and the stage's own state is restored. Then the same call runs on the
original instructions with all lifted code disabled, and that result is kept.
The two runs must agree on:

- every byte either run wrote, except the dead stack between the lowest
  stack pointer seen on the caller's stack and the entry stack pointer, and
  the part of the sound constructors' private stack that they used (tracked
  separately, so it never widens the first exclusion);
- the return registers for the function's return type, `$s0`–`$s7`,
  `$f20`–`$f31`, `$sp` and `$fp`;
- the stage state, file loads, sound random state, the host flags `live`,
  `armed`, `pad` and `in_sound`, and the number and every field of the sound
  events sent to the audio sink, including all track parameters.

Native callees inside a compared call are covered by the same comparison.
A call that reaches a thread switch cannot run twice. The attempt is undone,
the function runs once natively, and its callees are compared one by one.
Registers saved in a thread record are not compared, because they belong to
the frame that saved them.

Paired machines cover the rest. `native/tests/lockstep.c` runs the original
instructions in one machine and native code in another. After every step all
8 MB must agree, except thread stacks and saved registers. Leftover words are
passed from the first machine to the second. `--own-leftovers` keeps the
second machine's own, `--stage=N --retry=N` picks a start and `--seed=N`
plays generated input.

`native/tests/lift_compare.c` runs the Temple tape this way and prints the
counts per function. Append `--campaign` for the 37,376-step reference
route. It needs the owner's image and prints no game data.

## Tests

- `lift_fixture` (CTest, no media) lifts the synthetic sources in
  `native/tests/lift_fixture` and checks layout, bit fields, conversions,
  shifts, frames, helpers, copies, traps, a binding beyond index 32 and
  overlay gating. It also covers threads on host stacks (switch, restart,
  reuse, an interpreted partner, an error below another stack), pauses,
  leftover words, evaluation order and label tables. It runs the real
  interpreter on hand-written original instructions as negative controls:
  an extra non-stack write, a changed sound parameter and a write between
  the sound stack and the caller's stack are each reported; a write below
  the stack pointer is not.
- `machine` (CTest, no media) checks the real table: every Temple-overlay
  entry declines while the overlay is unloaded and a resident binding beyond
  index 32 runs on synthetic memory.
- The private [campaign](../README.md#campaign-private-regression) and
  [Temple](../README.md#temple-private-regression) checks.

## Extending

Prefer changes to the lifter over hand-written bridges. When a function is
rejected, its report line names the construct. Add support only with a
fixture case and clean comparison runs on both tapes. Never edit the
matching C to make it liftable.
