# Two resident byte scaling functions

| US N64 resident | PS1 SLUS-00476 resident | Stride | N64 bytes | PS1 callers |
|---|---|---:|---:|---:|
| 8005DA5C–8005DC10 | 8007A880–8007AA08 | 12 | 436 | 8 |
| 8005DC10–8005DDC4 | 8007AA08–8007AB90 | 8 | 436 | 5 |

Exclusive ends. Both N64 bodies were previously post-return candidates.
[Task 8C](../../tasks/task8c-handoff.md#evidence-standard-used) allows independent
cross-build corroboration. These are unusually distinctive pairs.

* Each N64 leaf starts at an unsigned byte load after a completed return.
  Both run twelve straight-line multiply, signed divide by 128 and byte
  store sequences. Each ends with a return and its final byte store in the
  delay slot. No interior entry or open edge. The next code starts a new
  0x20-byte frame with a six-tick wait loop.
* [Query the two PS1 starts](../../../../ps1/ghidra/README.md) in the resident image.
  Both are exact entries with 392-byte bodies. Calls to the former occur
  at 800792FC, 8007947C, 80079614, 80079764, 800798C0, 80079D68, 80079EE8
  and 8007A080. Calls to the latter occur at 80079A80, 80079B78, 8007A324,
  8007A528 and 8007A708. They supply s0 as a0, load a1 by unsigned halfword
  and ignore v0. Neither default Ghidra signature was used.
* The independent builds agree on the adjacent pair in order, the
  complete load and store offset lists, division and rounding, the final
  delay-slot store, and the following wait loop. PS1 scheduling differs
  from N64 throughout. No live N64 reference or platform-independent
  record type is asserted. The preceding N64 [hold](../../../research/held-boundaries.md)
  at 8005D9EC stays in assembly even with a stronger successor.

On N64 only a0 and a1 supply data. Callers must provide writable storage
through +2A or +1E respectively. No deliberate result is formed apart
from the stores. Each v0 is just a byte store source. Use a full word
multiplier without assuming the PS1 halfword bound. Multiply modulo 2^32,
interpret the low word as signed per the target compiler, then divide
toward zero. Plain period GCC -O2 matches both with no register bindings.

Run `python3 tools/trial.py "$ROM" scale_triples`. A local Unicorn check
also exercised the four stock leaves separately via synthetic calls.
For each buffer byte i in 0..47 initialize (i + n) modulo 256 for every
n in 0..255. Use multipliers INT_MIN, -129, -1, 0, 1, 127, 128, 129,
65535 and INT_MAX. All 2,560 cases per leaf returned with just the four
triples at 4 + k × stride updated as above. This tests arithmetic and
buffer effects, not in-game reachability.
