# Bridge clone failure pilot

**Review only. No promotion or coverage credit.** This tests whether a
target-specific source expression can reproduce the original unchecked
write on success and failure. The question for review is whether such
a representation can be considered on a per-site basis with an exact
linked body and differential checks for both outcomes. The current
[Task 13 holds](task13.md) remain in force.

Use the repository toolchain and research dependencies, including
Unicorn 2.1.4. Supply the clean USA Rev. 0 ROM locally.

```sh
python3 tools/bridge_clone.py baserom.z64
```

[The trial](../tests/bridge_clone.c) is outside the source manifest.
[The runner](../tools/bridge_clone.py) uses normal GCC compilation
and linking at the Bridge VMA. It rejects production overlap and
checks all 1,192 bytes of the scoped interval [802EE638, 802EEAE0)
before executing anything. The linked SHA-256 is
`f532192ca6ddc23c537136531019c02820f252283babe674699080c20a3b8ef0`.
No original instructions or data are stored in these files.

## Entry and extent

Bridge setup 802ECE78 constructs the callback address at 802ED330–34,
then calls 8002830C at 802ED338 with type 0x15. The next clone at
802ED348 installs 802EEAE0, also an independent matched entry.
The census closes 1,164 reachable bytes at 802EEAC4 with zero open edges
and zero shared bytes. The jump at 802EEABC returns to 802EE668 with a
nop delay slot. The remaining 28 bytes restore ra, s2, s1 and s0, unwind
the matching 0x48 frame and return with a nop delay slot. No outside
reference enters that epilogue. The cross-bank search also reports
8000E618 calling 802EE650. That site belongs to Temple setup (see
[the Temple analysis](omega-passages.md)), with no evidence of a Bridge interior entry.

## Static behavior and limits

Each pass clears 802F2200. Three signed halfword pairs at 802F20EC and
802F20F4 select triggers 0A, 18, 19 and region records 13F, 150, 180
(hexadecimal). The loop sets proximity bits for horizontal distances
below 200. Only values 35–37 of the region word at +44 hex allow the
rectangle and player +654 checks to reach the hit path. The 48-point
damage halfword is initialized once per process. The function at 8002E1FC can
alter it in place. The code updates the player action, sets the parent
arguments and requests entry 800604CC. The 60-tick wait follows the
actor store. Each completed scan ends with a two-tick wait.

## What the check exercises

Each row starts with two fresh synthetic machines. One uses stock
instructions throughout. The second substitutes the complete linked
trial in memory. Both execute the call at 802EEA78, its delay slot,
the original 8002830C allocator and the subsequent store in the delay
slot of the call to 80028794. For a completed call the runner stops
before the wait executes and checks a0 = 60. The child never runs.

| List state | Low page | Allocator result | Store at 802EEA90 | Outcome on both machines |
|---|---|---|---|---|
| One free child | Writable | 800EED80 | 800EF460 | Player actor installed |
| Empty | Writable | 00000000 | 000006E0 | Low word overwritten |
| Empty | Write-protected | 00000000 | 000006E0 | Write protection error, low word preserved |

The test checks the issuing PC, return register, address, width, value,
list links, count, parent and child memory. Unicorn reports the physical
address to the write hook. The saved v0 distinguishes a zero return
from a direct-mapped child. The deliberately protected page is a
test condition. This cannot establish a real N64 exception, a gameplay
hang or the frequency of exhaustion. No scheduler is simulated.

## Why the source form matters

Converting the result to a 32-bit unsigned integer before adding 6E0
avoids forming a member address through a null C object. On this target
the resulting word access still occurs if the allocator returned zero.
The conversion back to a pointer is implementation-specific. Accessing
invalid storage has no portable C guarantee. The exact compiled output
is essential. The trial assumes neither a nonnull result nor a harmless
low page. A check for zero, a fallback object or an early return would
change the behavior. The proof is specific to this compiler, this
routine and this store.

The owner recalls hangs in modified Sektor experiments. The
[custom effect code](https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/src/mkmszr/fighter_import/effects.py#L514-L564)
checks both lists before allocation. The [threshold](https://github.com/smeagol44/MKMSZ-Randomizer/blob/09c96fd6dbd3e73ce7c227c7ab6708040158d4a9/src/mkmszr/fighter_import/actions/robo_zap.py#L666)
is 16 for smoke. The check accepts exactly 16 before allocation.
That historical workaround gives no stock capacity invariant. See also
[the eight-site experiment](https://github.com/smeagol44/MKMSZ-Decomp/pull/88).
