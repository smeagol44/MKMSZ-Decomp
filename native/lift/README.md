# Lifted recovered C

`lift.py` turns the matching N64 C under `src/n64` into host C that runs
inside the campaign stage machine (`native/temple`) in place of the
interpreter. It reads the sources and never edits them. The output,
`lifted.c`, exists only in the build tree.

[Prometheus I](../../docs/campaigns/prometheus/prometheus1.md) introduced it.
[Aurora V](../../docs/campaigns/aurora/aurora5.md) extends it across the
campaign and measures an independent workload.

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
  and `expand_assignment`). Functions whose expressions have side effects on
  both sides of one operator, or more than one call with side effects among
  the arguments, are not lifted.

## What stays on the interpreter

The report (`lift-report.tsv` in the build tree) gives every function's
result. A function is not lifted when:

- it may switch stacks: it calls the scheduler's context assembly
  (`8007CA64`–`8007CBD0`), makes an indirect call whose target is unknown,
  or calls such a function directly or through helpers (taint flows to every
  caller, lifted or not);
- an `asm` statement gives a variable the stale contents of a register or a
  stack slot (`"=r"`, `"=m"` outputs not tied to an input). Register
  bindings and empty barriers are ignored;
- it uses a construct outside the supported subset: string literals, static
  locals, aggregate arguments or returns, variadic arguments other than
  32-bit integers and pointers, data without a known address, or computed
  `goto`;
- it divides by a 64-bit integer. The original calls a hand-written routine whose
  results differ from the host's for some divisors above 32 bits;
- [lift_holds.tsv](../../config/lift_holds.tsv) names it. Exact bytes do not
  settle an open runtime question, so such a function keeps running on the
  original instructions and their memory layout.

At run time the stage binds a lifted function only if no other hook (a
service, the hand bridge in `bridge.c`, the sound boundary) lies inside its
range. An immutable table contains all eight overlays. A PC hook requests
a lookup. The loaded file ID selects the entry on every dispatch, including
when two overlays have functions at precisely the same address. Calls
from other lifted code check the same state and fall back to the interpreter.

## Controls

| Variable | Effect |
|---|---|
| `AURORA_LIFT=off` | Bind nothing. Every function is interpreted. |
| `AURORA_LIFT_EXCLUDE=a,b` | Keep the named functions interpreted (for bisecting). |
| `AURORA_LIFT_VERIFY=1` | Compare each lifted call that enters from the interpreter with the original instructions (below). |
| `AURORA_LIFT_VERIFY=strict` | As above, and stop at the first difference. |

CMake option `AURORA_LIFT` is `AUTO` (lift when `pycparser` and a GCC or
Clang driver are available), `ON` (require them) or `OFF` (empty table, no
Python needed). Install the parser with
`python3 -m pip install -r native/lift/requirements.txt`. With clang-cl the
build preprocesses with the `clang` next to it; GCC and Clang preprocessing
produce identical output.

## Comparison mode

With `AURORA_LIFT_VERIFY`, every lifted call entered from the interpreter
runs twice. The native run executes with a byte journal. Its writes are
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
`native/tests/lift_compare.c` runs the Temple tape this way and prints the
counts per function. Append `--campaign` for the 37,376-step reference
route. It needs the owner's image and prints no game data.

## Tests

- `lift_fixture` (CTest, no media) lifts the synthetic sources in
  `native/tests/lift_fixture` and checks layout, bit fields, conversions,
  shifts, frames, helpers, copies, traps, rejection, a binding beyond index
  32 and overlay gating. It runs the real interpreter on hand-written
  original instructions as negative controls: an extra non-stack write, a
  changed sound parameter and a write between the sound stack and the
  caller's stack are each reported; a write below the stack pointer is not.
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
