# Omega VII · Resident floor test

[8000BA60](../src/floor_margin.c) owns the 160 bytes between matched
8000B8A0 and 8000BB00. Its sole return is at 8000BAF8 with a nop
delay slot. Six matched calls at 8000484C, 80004948, 80004A18,
80004B14, 80005898 and 8000BD14 supply two words and branch on the
integer result. The first word is overwritten. Only a1 contributes
to the test, with observed margins 96 and 160.

The controller's signed halfword at +6D2 selects the 184-byte record.
[8004B71C](../src/segment_wp_8004b71c.c) independently uses the same
table, count and signed first/last endpoint offsets. With actor
render bit 0x10 set, the test accepts X at or above the first endpoint
plus margin. Otherwise it accepts X at or below the last endpoint
minus margin. Equality passes. X uses an arithmetic shift by eight.
Guest address arithmetic and endpoint sums wrap as 32-bit words.
The routine assumes readable stock records. No bounds or count
checks have been added.

GCC 2.7.2 -O2 uses [register constraints](register-constraints.md) and
an empty scheduling barrier for the final conditional return. Removing
any subset of the seven constraints in this source changes the linked
instructions. No incoming register state other than the arguments is
assumed.

```sh
python3 tools/trial.py "$ROM" floor_margin
python3 tools/register_constraints.py
```
