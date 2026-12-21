# Omega · Resident combo parser

Global 8004D764–8004D9A8 (exclusive) contributes 580 bytes. Baseline
b2a03e3 has a contiguous, unshared range with no outside interior
transfer. At 8004D564 the caller passes the address of its argument
slot. It tests the returned low half against 0x8000. Only success writes
the selected record back through that slot.

## Stock tables and call targets

The maintained 8004D280 and 8004D3A8 index 800A10D8 and 800A1060
respectively by actor +0x78, testing the pointer before entering
8004D4C0. To reproduce the static walk in the clean US ROM, convert
resident VA to file offset by subtracting 0x80000000 and adding 0xC00.
Read 30 big-endian words from each base, stopping at the next table.
The 6 and 9 nonzero roots lead to 31 distinct 16-byte records from
800B10B0 through 800B1290. Include the next sequential alternative
until the first halfword has bit 15 set. Follow a negative +0xC word
to the next list except for animation 0x1111 at +2. Its sole record at
800B1160 calls 8003E0DC, which ends through 8000B830 and 800328FC.
The latter's paths restart via 8007CB84, directly or via 80057098.

The low nibble at +4 ranges over events 0, 1, 3 and 4. Even words
of 8009AF98 point to the same five side histories cleared by 8004D9FC.
The second halfword is selected by comparing to 802E83DC. The five
extra-input tests separately compare to player_actor and exclude the
previous event. The expected event store at 8004D7A8 occupies the
last aligned word of the existing 0x720-byte controller, consistent
with the stock combo section of Player-Actions-and-Special-Moves.
The controller size assertion still applies.

The low byte at +8 is zero or indexes the following calls at 8004D948.
Each nonzero case uses a maintained no-argument integer predicate.
Only the low half of the result is compared against 0x4000.

| Code | Word at 800A1170 | Target |
|---|---:|---|
| 1 | 0 | 8004DA9C |
| 4 | 3 | 8004DAEC |
| 5 | 4 | 8004DB3C |

The declaration leaves unrelated slots untyped. GCC 2.7.2 hoists the
history base with a flat array and twice the event index. A structure
of pointer pairs changed the hoisted addresses. Keeping the strike and
condition in one halfword recovers the +8 induction pointer.

```sh
make census
python3 tools/workbench.py check global 8004D764 8004D9A8 src/n64/resident/combat/combo_parser.c --dir build/check-4d7
```
