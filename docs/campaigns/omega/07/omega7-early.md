# Omega VII · Resident decisions and stage setup

## Distance tests

The matched caller 800095F4 calls 80009DAC at 80009604 with no
arguments and consumes no result. The closed range ends at 80009FBC,
between two maintained neighbors. It saves ra and returns at 80009FB4
with the final delay slot. Its 528 bytes match with the normal GCC
profile in `decision_ranges`, alongside the unchanged 80008EC4.

Both comparisons subtract signed positions after shifting right by
eight. Their differences fit an int on this target. Retain both reads,
the thresholds 289 and 273, the intermediate actor and controller tests
and the call to 80006854 even though stationary positions outside the
first range cannot enter the second. The two process targets agree with
the maintained void entries. The existing restart macro preserves the
save sequence and the extra target in a1.

## Table-dispatched process entries

Both production entries and the held trial are closed resident intervals between already matched
neighbors. Each saves ra, returns through its own epilogue and reads its
inputs from established globals. The indirect dispatchers call through a
process pointer with no explicit arguments and discard the result.
These are static ownership chains, independent of the GCC matches.

* 8000B34C–8000B56C (544 bytes). 8000B208 passes 8009A834 to 8000B630
  at 8000B234. The latter can advance one slot before the indirect call
  at 8000B6FC. The +4 word is 8000B34C. The character table load at
  +0x20 passes a word to the established 8002BA04 with selector 1.
  Preserve the three distinct restart targets and the early 0x104 test.
* **Held** 8000C6D8–8000C958 (640 trial bytes, zero credit). 80004190 passes the character list
  selected from 800A32B4 to 80007914 at 800041F4. Character 0x15
  selects 800A3278. The count is two and its first callback is 8000C6D8.
  This independently agrees with the armed-grunt entry in the canonical
  [registry](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Function-Registry.md)
  and [enemy research](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Enemy-Randomization.md).
  Keep the shifted horizontal delta, sign correction, nonzero test and
  strict 450 bound. The vertical delta stays in fixed point. Unsigned
  arithmetic preserves the low word, with the period compiler's signed
  conversion and arithmetic shift. As at 8002E538, the signed divide
  retains both stock exception checks. A hypothetical INT_MIN / -1
  would trap on target and is outside the portable C domain. With
  player x = 0x7fffffff, other x = 0x80000000 and y difference
  0x80000000, the shifted word is -1 before division. No proof
  excludes this case on every path. Keep the function in assembly.
  Recheck the [trial](../../../../experiments/omega7/aim.c) separately with
  `python3 tools/workbench.py --rom "$ROM" check global 8000C6D8 8000C958 experiments/omega7/aim.c`.
* 8000C994–8000CCFC (872 bytes). 80004288 passes the list selected from
  800A34C8 at 80004304. Character 0x1B selects 800A3488, count eight,
  with 8000C994 first. The initial 80045A0C call passes no argument
  and ignores the result. The callee loads the current actor and sets
  up its own first argument before its first call. It stays in assembly,
  including its controller allocation. Preserve the four signed tests
  and wait loop, including its continuation while the action differs
  from 0x61E.

80007914 takes the low half of the count to 80015F80, which selects
one through count for nonzero counts, and calls the indexed word at
80007940. Recheck these table links against local stock input and
compile the complete normal GCC units without fixed registers.

```sh
PYTHONPATH=tools python3 - "$ROM" <<'PY'
import struct, sys
from layout import DELTA, read_rom
rom = read_rom(sys.argv[1])
def word(pc):
    return struct.unpack_from(">I", rom, pc - DELTA)[0]
assert word(0x8009A834 + 4) == 0x8000B34C
for base, index, count, entry in [(0x800A32B4, 0x15, 2, 0x8000C6D8),
                                  (0x800A34C8, 0x1B, 8, 0x8000C994)]:
    table = word(base + 4 * index)
    assert (word(table), word(table + 4)) == (count, entry)
PY
python3 tools/trial.py "$ROM" decision_ranges decision_tables
```

## Resident restart

The matched 80003ACC installs 80003B54 via its restart at 80003B3C.
It also appears in the restart sequences in 800328FC and
`segment_8005_w3`. This chain establishes the entry independently
of the unresolved 80003700. The range is closed between 80003ACC
and 80003E68. The frame saves and restores ra and s0, with the
last return and delay slot at 80003E60 and 80003E64. No incoming
arguments or return value are required. Reuse `MovingRecord` for
the 0xB8 stride and the +0x14 flag update.

The only aligned direct transfer to stub 8000B85C in mapped code
is the call at 80003D6C, with 0x10 written to a0 in its delay slot.
There is no literal 8000B85C pointer in the image. The new parameter
records this unused argument without assigning it a meaning. The
empty body is unchanged. Without it, GCC schedules the 0x8000
constant into the wrong call slot. Normal GCC reproduces all 788
bytes and all 30 prior stub bodies. Recheck with
`python3 tools/trial.py "$ROM" decision_resume stubs`.

## Display setup

The maintained 8001B55C calls 8000060C at 8001B564 with no incoming
parameter or consumed result. Its single frame lies between 80000590
and 800008D4, with the return and its delay at 800008CC and 800008D0.
The two display-list slots and the two buffer addresses use distinct
strides, 0x17800 and 0x25800. The queue layout follows `queue_setup`.
The 80000700 call to 800018C0 passes 801AE688 in a0, unused by the
callee. The conditional timer uses a 64-bit unsigned product and the
unsigned divide helper at [80098210](../02/omega2-parameters.md), with a
constant nonzero divisor. Keep the O32 address words and message tokens
local to the matching target.

The SDK osCreateThread at 8008ECD0 subtracts 16 from the stack-top
argument before saving sp. The calls at 80000790 and 800007D8 give
threads 4 and 8 initial windows [800B71F0,800B7200) and
[800B7520,800B7530). The first window ends at the next thread's
object. Refer to the two distinct objects independently, without
guessing full stack sizes. The same SDK contract establishes one
pointer argument for 80000A70, 80000B20 and thread 3's entry
800016F0. Normal GCC reproduces 712 bytes and all existing bodies in
the affected units. Recheck with
`python3 tools/trial.py "$ROM" display_setup segment_8000 queue_setup segment_wp_80000b20 segment_wp_800016f0`.

## Resident startup and first thread

The startup trampoline at 80000434 enters the independently established
root 80000450. Its 92 bytes end at 800004AC. After SDK osInitialize it
installs 800004AC as thread 1 via osCreateThread at 80000488. That
callback takes the pointer argument unused and starts thread 2 with
entry 80000590 at 80000564. Apply the same initial-sp rule as above
at stack tops 800B46F8 and 800B58B0. These are also the starts of
the next thread object and the PI message buffer, respectively.

The callback selects a VI mode by the boot TV word, keeping mode
storage opaque. Preserve the PI queue count of 480 and the idle
loop at 80000574. The 208 reachable bytes are followed by a 20-byte
detached epilogue that unwinds the same 32-byte frame, restores ra
and s0 from their matching slots and ends exactly at 80000590. No
edge enters the epilogue independently. Normal GCC emits all 228
bytes per the existing [extent convention](../../tasks/task8b/README.md).
Recheck with `python3 tools/trial.py "$ROM" thread_start segment_8000`.

## Completed-buffer swap

Thread 4's maintained 80000A70 calls 80000C5C at 80000ACC for message
2 without arguments or a consumed result. The range lies between
80000B6C and 80000E24, returning at 80000E1C with one delay slot.
8000060C sets up event 9 with that token and initializes the slot
pair. 80000F4C publishes an index from 0 to 1 before starting work.
Keep the observed unchecked address arithmetic and the two volatile
transfers. This does not prove timing or the absence of stray events.
No safety behavior is added.

The three OSViMode bases agree with the boot selection at 800004AC.
Offsets +1C and +20 are hStart and xScale. The default path also
saves first-field yScale and vStart at +2C and +30. All saved words
correspond to the maintained restore at 800010B8. The constant
adjustment wraps at 32 bits before storing the word. One local a1
allocation fixes GCC's scheduling of the scale load on that path.
It is initialized from memory within the branch, never from an input
register. Normal GCC reproduces 456 bytes. Recheck with
`python3 tools/trial.py "$ROM" display_swap` and
`python3 tools/register_constraints.py`.

## Type-4 stream expansion

The maintained actor update calls 8000322C at 800185D8. Its dispatch
bounds the index to six entries. Word 4 at 800A9FC8 points to
800032D8. That arm alone justifies 80003428 independently of exact
code generation. Its call at 800032EC passes the original source in
a0 and the address of the output cursor at sp+0x10 in a1. The
delay slot sets that cursor from 800EEB8C. Afterward the caller
reads the updated cursor without consuming a return value. The
closed leaf range between the maintained 8000339C and 8000353C
ends with the cursor write in the return delay slot at 80003538.
The dispatcher's own unchecked default return remains in assembly.

The little-endian offset is relative to source+4. Cast the high byte
to unsigned before shifting by 24. The flag stream is MSB-first.
Copies from the 1024-byte circular window are forward and can see
earlier writes from the current copy. A zero source index terminates
the stream. Keep the existing history contents and initial write
position 1. The function requires a valid terminated stream and
sufficient output space. No new malformed-input policy is implied.

The two empty tied operands preserve the initialized stream bases,
keeping GCC from folding both into source-relative offsets. The t3
binding keeps the flag pointer distinct from the shifting bit. No
incoming register values or emitted instructions are supplied. Recheck
all 276 bytes including the leaf return with
`python3 tools/trial.py "$ROM" stream_type4` and
`python3 tools/register_constraints.py`.

## Display-list submission

The maintained wrapper 8001B53C calls 800009AC at 8001B544 with
neither arguments nor consumed result. The single frame ends at
80000A48 between two maintained neighbors. The matched producer
800008E4 selects one of two display lists and sets the cursor.
800009AC publishes the pending index and writes the byte distance
to +8. Its 800011C4 call sends message 4, which 80000A70 passes
to 80000F4C. That handler consumes the pending index and passes
it to 80001228, which uses +8 as the task data size.

Keep the same valid-slot precondition as the producer. The three
distinct loads from 80291C00 in stock code use the existing
[volatile declaration](../../../../src/n64/resident/render/display_lists.c) with one
storage binding. This resolves the [Task 8c](../../tasks/task8c-handoff.md)
load issue without aliases or extra volatility. Holding the middle
load in a1 preserves the assignment slot across the unsigned O32
byte subtraction. The binding uses a C assignment and takes no
argument in a1. This establishes the instruction order, without
claiming concurrent safety. Normal GCC reproduces 156 bytes.
Recheck with `python3 tools/trial.py "$ROM" display_submit` and
`python3 tools/register_constraints.py`.
