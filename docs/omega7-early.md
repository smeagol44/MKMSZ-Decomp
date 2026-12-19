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
  Recheck the [trial](../experiments/omega7/aim.c) separately with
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
