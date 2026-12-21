# Sequence flags and driver calls

These 15 resident IDO -O2 functions add 5,072 bytes. They extend the
[sequence controls](../01/omega-wess.md) and [shared view](../../../../src/n64/include/sequence.h).
Names describe the observed operations. No original identifiers,
playback tests or sound-quality conclusions are implied.

## Entry and extent evidence

The intake census has one continuous range and zero shared bytes per
row. Each listed call is a stock JAL site. Each interval ends after its
own return delay slot. The seven unresolved edges are returning JALRs
inside those intervals, shown with their instruction address below.
They select a driver callback and resume at the next loop operation.
None dispatches to another part of the enclosing function.

| Entry | Exclusive end | Example caller site | Bytes | Indirect call |
|---|---|---|---:|---|
| 8007F258 | 8007F458 | 8007F200 | 512 | 8007F3B8 |
| 8007F5E4 | 8007F7D0 | 8007F59C | 492 | 8007F730 |
| 8007FADC | 8007FCBC | 8007FAC4 | 480 | 8007FC24 |
| 8007FD28 | 8007FF04 | 8007FD10 | 476 | 8007FE6C |
| 8007FF30 | 8007FF80 | 80080484 | 80 | |
| 8007FF80 | 8007FFD0 | 800801EC | 80 | |
| 8007FFD0 | 80080098 | 80064A20 | 200 | |
| 800800D8 | 800802A4 | 800800C0 | 460 | 80080224 |
| 800802A4 | 8008035C | 80064A40 | 184 | |
| 8008038C | 800804F4 | 80080374 | 360 | |
| 800804F4 | 800805AC | 80064A64 | 184 | |
| 800805EC | 800807D4 | 800805D4 | 488 | 80080730 |
| 800807D4 | 8008087C | 8001544C | 168 | |
| 800808AC | 80080A38 | 80080894 | 396 | |
| 80081204 | 80081404 | 800811AC | 512 | 80081364 |

## Shared layout and edge cases

At 800BA54C the state pointer leads to byte counts at +4 and +A
and arrays at +18 and +1C. Slots stride by 0x18 and tracks by 0x50.
Slot +C indexes the second array through unsigned bytes. FF consumes
an index without consuming a track. A non-FF index consumes a track
even if its kind fails the filter. The outer scans also differ. The
ID and handle loops decrement active on every active slot. The
unfiltered flag handlers at 8007F5E4, 800805EC and 800808AC require
the flag as well. Preserve both the byte access at 800A8017 and the
full word access at 800A8014.

The driver byte at track +10 indexes the word table at 800A7FD0.
Its first two values are 800A80F0 and 800A81A0. The callback offsets
+14, +18 and +30 select (800849FC, 80086A9C), (80084B78, 80086B34)
and (80084BE4, 80086FB8). The existing shutdown path uses +4.
For +30 both consumers read byte 1 via track +34. The two senders
save that pointer, point it at a two-byte local, write opcode 12 and
the previous +D byte, clear +D, call and restore the pointer. Only
the first two bytes are established. Both markers at 800A81EC and
800A81F0 are written before entering the critical section.

8007FF30 and 8007FF80 update two flags separately. The byte at slot
+5 wraps before the zero test. Command 6 handles the slot before
the optional callback, while command 8 does so after it. The +14
callbacks temporarily use the word managed by 800862D0 and 800862C4
only when the extra parameter is present. 80064A38 leaves its a0
intact through the call at 80064A40. The callee checks the same ID
and enqueues all four bytes for command 7. Making this forwarding
explicit retains the caller's previous digest.
